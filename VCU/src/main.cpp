#include <Arduino.h>
#include "wifi_control.h"
#include "motor_control.h"
#include "encoder.h"
#include "can_communication.h"

namespace {
constexpr uint32_t kCommandTimeoutMs = 1000;
uint32_t lastCanUpdate = 0;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nVCU 시작");
  MotorControl::begin(); Encoder::begin(); WifiControl::begin(); CanCommunication::begin();
}
void loop() {
  WifiControl::update(); Encoder::update(); CanCommunication::update();
  const bool timedOut = !WifiControl::isClientConnected() ||
      (millis() - WifiControl::lastCommandMillis() > kCommandTimeoutMs);
  const uint8_t throttle = timedOut ? 0 : WifiControl::throttlePercent();
  const uint8_t brake = timedOut ? 100 : WifiControl::brakePercent();
  char gear = timedOut ? 'P' : WifiControl::gear();
  // P/N에서는 구동 명령을 제거하고, 브레이크가 액셀보다 우선하도록 모듈에 전달합니다.
  if (gear == 'P' || gear == 'N' || brake > 0) MotorControl::stop();
  else MotorControl::update(throttle, brake, gear);

  if (millis() - lastCanUpdate >= 100) {
    lastCanUpdate = millis();
    const uint16_t speed = static_cast<uint16_t>(constrain(Encoder::vehicleSpeedKmh() * 100.0f, 0.0f, 65535.0f));
    CanCommunication::sendVehicleData(speed, Encoder::leftRpm(), Encoder::rightRpm());
    // 상태 변경 감지 로직을 추가하기 전까지 두 상태 프레임도 100ms마다 전송 요청합니다.
    CanCommunication::sendGear(gear);
    CanCommunication::sendBodyCommand(brake > 0, WifiControl::leftSignal(),
        WifiControl::rightSignal(), WifiControl::hazardSignal());
  }
}
