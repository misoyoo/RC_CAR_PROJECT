#include "motor_control.h"
#include <cmath>

#ifndef RC_MOTOR_OUTPUT_ENABLE
#define RC_MOTOR_OUTPUT_ENABLE 0
#endif
#ifndef MOTOR_DIR1_PIN
#define MOTOR_DIR1_PIN 16
#endif
#ifndef MOTOR_PWM1_PIN
#define MOTOR_PWM1_PIN 17
#endif
#ifndef MOTOR_DIR2_PIN
#define MOTOR_DIR2_PIN 18
#endif
#ifndef MOTOR_PWM2_PIN
#define MOTOR_PWM2_PIN 19
#endif
// 모터 배선 극성에 따라 좌/우 회전 방향이 반대이면 1로 설정하세요.
#ifndef MOTOR_LEFT_INVERT
#define MOTOR_LEFT_INVERT 0
#endif
#ifndef MOTOR_RIGHT_INVERT
#define MOTOR_RIGHT_INVERT 0
#endif
// 가속 시 초당 최대 스로틀 상승률 (%/s, 기본 200%/s = 0→100% 약 0.5초 소프트 스타트)
#ifndef MOTOR_RAMP_UP_PCT_PER_SEC
#define MOTOR_RAMP_UP_PCT_PER_SEC 200.0f
#endif

namespace {
constexpr uint8_t kLeftPwmChannel = 0;
constexpr uint8_t kRightPwmChannel = 1;
constexpr uint32_t kPwmFrequencyHz = 10000;
constexpr uint8_t kPwmResolutionBits = 8;

bool stopped = true;
bool fault = false;
float rampedThrottle = 0.0f;
uint32_t lastUpdateMs = 0;

void applyHardwareStop() {
#if RC_MOTOR_OUTPUT_ENABLE
  ledcWrite(kLeftPwmChannel, 0);
  ledcWrite(kRightPwmChannel, 0);
  digitalWrite(MOTOR_DIR1_PIN, LOW);
  digitalWrite(MOTOR_DIR2_PIN, LOW);
#endif
}
}  // namespace

namespace MotorControl {
void begin() {
  stopped = true;
  fault = false;
  rampedThrottle = 0.0f;
  lastUpdateMs = millis();

#if RC_MOTOR_OUTPUT_ENABLE
  if (MOTOR_DIR1_PIN < 0 || MOTOR_PWM1_PIN < 0 || MOTOR_DIR2_PIN < 0 || MOTOR_PWM2_PIN < 0) {
    fault = true;
    Serial.println("모터 오류: MDD10A 핀 번호가 올바르지 않습니다");
    return;
  }
  pinMode(MOTOR_DIR1_PIN, OUTPUT);
  pinMode(MOTOR_DIR2_PIN, OUTPUT);
  digitalWrite(MOTOR_DIR1_PIN, LOW);
  digitalWrite(MOTOR_DIR2_PIN, LOW);

  ledcSetup(kLeftPwmChannel, kPwmFrequencyHz, kPwmResolutionBits);
  ledcSetup(kRightPwmChannel, kPwmFrequencyHz, kPwmResolutionBits);
  ledcAttachPin(MOTOR_PWM1_PIN, kLeftPwmChannel);
  ledcAttachPin(MOTOR_PWM2_PIN, kRightPwmChannel);
  applyHardwareStop();
  Serial.printf("MDD10A 모터 출력 활성 (L: DIR=%d/PWM=%d, R: DIR=%d/PWM=%d, 램핑=%.0f%%/s)\n",
      MOTOR_DIR1_PIN, MOTOR_PWM1_PIN, MOTOR_DIR2_PIN, MOTOR_PWM2_PIN,
      static_cast<float>(MOTOR_RAMP_UP_PCT_PER_SEC));
#else
  Serial.println("모터 GPIO 출력 비활성 (안전 브레드보드 모드; 주행은 -e drive 사용)");
#endif
}

void stop() {
  stopped = true;
  rampedThrottle = 0.0f;
  lastUpdateMs = millis();
  applyHardwareStop();
}

void update(uint8_t throttlePercent, uint8_t brakePercent, char gear) {
  if (fault || brakePercent > 0 || (gear != 'D' && gear != 'R') || throttlePercent == 0) {
    stop();
    return;
  }

  const uint32_t now = millis();
  const uint32_t dtMs = now - lastUpdateMs;
  lastUpdateMs = now;

  const float target = static_cast<float>(throttlePercent > 100 ? 100 : throttlePercent);
  if (target > rampedThrottle && MOTOR_RAMP_UP_PCT_PER_SEC > 0.0f) {
    const float maxStep = (static_cast<float>(MOTOR_RAMP_UP_PCT_PER_SEC) * static_cast<float>(dtMs)) / 1000.0f;
    rampedThrottle += maxStep;
    if (rampedThrottle > target) rampedThrottle = target;
  } else {
    // 감속은 지연 없이 즉시 반영합니다.
    rampedThrottle = target;
  }

  stopped = false;

#if RC_MOTOR_OUTPUT_ENABLE
  const bool reverse = (gear == 'R');
  const bool leftDir = MOTOR_LEFT_INVERT ? !reverse : reverse;
  const bool rightDir = MOTOR_RIGHT_INVERT ? !reverse : reverse;
  const uint8_t duty = static_cast<uint8_t>(lroundf((rampedThrottle * 255.0f) / 100.0f));

  digitalWrite(MOTOR_DIR1_PIN, leftDir ? HIGH : LOW);
  digitalWrite(MOTOR_DIR2_PIN, rightDir ? HIGH : LOW);
  ledcWrite(kLeftPwmChannel, duty);
  ledcWrite(kRightPwmChannel, duty);
#endif
}

bool isStopped() { return stopped; }
bool isOutputEnabled() { return RC_MOTOR_OUTPUT_ENABLE != 0; }
uint8_t appliedThrottlePercent() {
  return static_cast<uint8_t>(constrain(lroundf(rampedThrottle), 0L, 100L));
}
bool hasFault() { return fault; }
}  // namespace MotorControl
