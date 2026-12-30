#include <Arduino.h>
#include "wifi_control.h"
#include "motor_control.h"
#include "encoder.h"
#include "can_communication.h"

namespace {
constexpr uint32_t kCommandTimeoutMs = 2500;
constexpr uint32_t kDirectionShiftDwellMs = 300;
constexpr uint32_t kEncoderFaultDelayMs = 1500;
constexpr uint8_t kEncoderFaultMinThrottle = 25;

constexpr uint8_t kFaultMotor = 0x01;
constexpr uint8_t kFaultEncoder = 0x02;
constexpr uint8_t kFaultWifiTimeout = 0x04;
constexpr uint8_t kFaultCanError = 0x08;
constexpr uint8_t kFaultEmergencyStop = 0x10;

char activeGear = 'P';
uint32_t stoppedSinceMs = 0;
uint32_t driveNoPulseSinceMs = 0;
uint32_t lastCanPeriodicMs = 0;
uint32_t lastBodySendMs = 0;
uint8_t lastFaultMask = 0xFF;
uint8_t lastBodyFlags = 0xFF;

bool isOppositeDriveGear(char current, char requested) {
  return (current == 'D' && requested == 'R') || (current == 'R' && requested == 'D');
}

void logFaultState(uint8_t mask) {
  Serial.printf("VCU 상태/오류 [0x%02X]: 모터=%u 엔코더=%u WiFi끊김=%u CAN오류=%u 비상정지=%u 기어=%c\n",
      mask,
      (mask & kFaultMotor) != 0,
      (mask & kFaultEncoder) != 0,
      (mask & kFaultWifiTimeout) != 0,
      (mask & kFaultCanError) != 0,
      (mask & kFaultEmergencyStop) != 0,
      activeGear);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nVCU 시작 (ESP32-WROOM-32D)");
  MotorControl::begin();
  Encoder::begin();
  WifiControl::begin();
  CanCommunication::begin();
  stoppedSinceMs = millis();
}

void loop() {
  WifiControl::update();
  Encoder::update();
  CanCommunication::update();
  const uint32_t now = millis();

  const uint32_t lastCommand = WifiControl::lastCommandMillis();
  const bool wifiTimedOut = (lastCommand == 0) ||
      (static_cast<int32_t>(now - lastCommand) > static_cast<int32_t>(kCommandTimeoutMs));
  const bool eStop = WifiControl::emergencyStop();

  uint8_t throttle = (wifiTimedOut || eStop) ? 0 : WifiControl::throttlePercent();
  uint8_t brake = (wifiTimedOut || eStop) ? 100 : WifiControl::brakePercent();
  const char requestedGear = (wifiTimedOut || eStop) ? 'P' : WifiControl::gear();

  const bool wheelsStopped = (Encoder::leftRpm() == 0) && (Encoder::rightRpm() == 0);
  if (!MotorControl::isStopped() || !wheelsStopped) {
    stoppedSinceMs = now;
  }

  // R <-> D 전환 시 완전 정지(RPM 0 + 정지 유지 시간) 확인 후 방향을 변경합니다.
  bool waitingDirectionStop = false;
  if (isOppositeDriveGear(activeGear, requestedGear)) {
    if (MotorControl::isStopped() && wheelsStopped && (now - stoppedSinceMs >= kDirectionShiftDwellMs)) {
      activeGear = requestedGear;
      Serial.printf("기어 안전 전환 완료: %c\n", activeGear);
    } else {
      waitingDirectionStop = true;
      throttle = 0;
    }
  } else {
    activeGear = requestedGear;
  }

  // 브레이크 우선, P/N 및 방향 전환 대기 시 구동 금지
  if (eStop || wifiTimedOut || waitingDirectionStop ||
      activeGear == 'P' || activeGear == 'N' || brake > 0) {
    MotorControl::stop();
  } else {
    MotorControl::update(throttle, brake, activeGear);
  }

  // 엔코더 신호 이상 감지 (모터 출력 활성 상태에서 일정 출력 이상인데 펄스가 없는 경우)
  bool encoderFault = false;
  if (MotorControl::isOutputEnabled() &&
      MotorControl::appliedThrottlePercent() >= kEncoderFaultMinThrottle &&
      wheelsStopped) {
    if (driveNoPulseSinceMs == 0) driveNoPulseSinceMs = now;
    if (now - driveNoPulseSinceMs >= kEncoderFaultDelayMs) encoderFault = true;
  } else {
    driveNoPulseSinceMs = 0;
  }

  uint8_t faultMask = 0;
  if (MotorControl::hasFault()) faultMask |= kFaultMotor;
  if (encoderFault) faultMask |= kFaultEncoder;
  if (wifiTimedOut) faultMask |= kFaultWifiTimeout;
  if (CanCommunication::hasCommError()) faultMask |= kFaultCanError;
  if (eStop) faultMask |= kFaultEmergencyStop;
  if (faultMask != lastFaultMask) {
    lastFaultMask = faultMask;
    logFaultState(faultMask);
  }

  const bool brakeLight = (brake > 0) || eStop || wifiTimedOut;
  const bool leftLight = !eStop && WifiControl::leftSignal();
  const bool rightLight = !eStop && WifiControl::rightSignal();
  const bool hazardLight = eStop || WifiControl::hazardSignal();
  const uint8_t bodyFlags = (brakeLight ? 0x01 : 0) | (leftLight ? 0x02 : 0) |
                            (rightLight ? 0x04 : 0) | (hazardLight ? 0x08 : 0);

  // 0x102는 상태 변경 시 즉시 송신
  if (bodyFlags != lastBodyFlags) {
    lastBodyFlags = bodyFlags;
    lastBodySendMs = now;
    CanCommunication::sendBodyCommand(brakeLight, leftLight, rightLight, hazardLight);
  }

  // 100 ms 주기 프레임 송신 (0x100, 0x101, 0x102 갱신)
  if (now - lastCanPeriodicMs >= 100) {
    lastCanPeriodicMs = now;
    const uint16_t speed = static_cast<uint16_t>(
        constrain(Encoder::vehicleSpeedKmh() * 100.0f, 0.0f, 65535.0f));
    CanCommunication::sendVehicleData(speed, Encoder::leftRpm(), Encoder::rightRpm());
    CanCommunication::sendGear(activeGear);
    if (now - lastBodySendMs >= 100) {
      lastBodySendMs = now;
      CanCommunication::sendBodyCommand(brakeLight, leftLight, rightLight, hazardLight);
    }
  }
  delay(1);
}
