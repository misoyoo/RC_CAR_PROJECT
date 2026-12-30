#include "encoder.h"
#include <cmath>

#ifndef RC_ENCODER_ENABLE
#define RC_ENCODER_ENABLE 0
#endif
#ifndef ENC_L_A_PIN
#define ENC_L_A_PIN 25
#endif
#ifndef ENC_L_B_PIN
#define ENC_L_B_PIN 26
#endif
#ifndef ENC_R_A_PIN
#define ENC_R_A_PIN 32
#endif
#ifndef ENC_R_B_PIN
#define ENC_R_B_PIN 33
#endif
// 5V Push-Pull 엔코더에 저항 분압(1k/2k)을 적용한 경우 0으로 변경하세요.
#ifndef RC_ENCODER_USE_PULLUP
#define RC_ENCODER_USE_PULLUP 1
#endif
#ifndef ENC_L_INVERT
#define ENC_L_INVERT 0
#endif
#ifndef ENC_R_INVERT
#define ENC_R_INVERT 0
#endif

// 실제 모터/엔코더 사양 확인 후 platformio.ini의 빌드 플래그로 조정하세요.
#ifndef ENC_COUNTS_PER_REV
#define ENC_COUNTS_PER_REV 360.0f
#endif
#ifndef WHEEL_CIRCUMFERENCE_M
#define WHEEL_CIRCUMFERENCE_M 0.2042f
#endif

namespace {
constexpr float kCountsPerWheelRev = static_cast<float>(ENC_COUNTS_PER_REV);
constexpr float kWheelCircumferenceM = static_cast<float>(WHEEL_CIRCUMFERENCE_M);
constexpr uint32_t kSampleWindowMs = 100;

portMUX_TYPE encoderMux = portMUX_INITIALIZER_UNLOCKED;
volatile int32_t leftCount = 0;
volatile int32_t rightCount = 0;
volatile uint32_t lastPulseMs = 0;

int16_t measuredLeftRpm = 0;
int16_t measuredRightRpm = 0;
float measuredSpeedKmh = 0.0f;
uint32_t lastSampleMs = 0;

#if RC_ENCODER_ENABLE
void IRAM_ATTR onLeftEncoderA() {
  const bool bHigh = digitalRead(ENC_L_B_PIN) != 0;
  const int32_t delta = (bHigh ? -1 : 1) * (ENC_L_INVERT ? -1 : 1);
  portENTER_CRITICAL_ISR(&encoderMux);
  leftCount += delta;
  portEXIT_CRITICAL_ISR(&encoderMux);
}

void IRAM_ATTR onRightEncoderA() {
  const bool bHigh = digitalRead(ENC_R_B_PIN) != 0;
  const int32_t delta = (bHigh ? -1 : 1) * (ENC_R_INVERT ? -1 : 1);
  portENTER_CRITICAL_ISR(&encoderMux);
  rightCount += delta;
  portEXIT_CRITICAL_ISR(&encoderMux);
}
#endif

int16_t clampRpm(float rpm) {
  if (rpm > 32767.0f) return 32767;
  if (rpm < -32768.0f) return -32768;
  return static_cast<int16_t>(lroundf(rpm));
}
}  // namespace

namespace Encoder {
void begin() {
  measuredLeftRpm = 0;
  measuredRightRpm = 0;
  measuredSpeedKmh = 0.0f;
  lastSampleMs = millis();
  lastPulseMs = 0;

#if RC_ENCODER_ENABLE
  const uint8_t mode = RC_ENCODER_USE_PULLUP ? INPUT_PULLUP : INPUT;
  pinMode(ENC_L_A_PIN, mode);
  pinMode(ENC_L_B_PIN, mode);
  pinMode(ENC_R_A_PIN, mode);
  pinMode(ENC_R_B_PIN, mode);
  attachInterrupt(digitalPinToInterrupt(ENC_L_A_PIN), onLeftEncoderA, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_R_A_PIN), onRightEncoderA, RISING);
  Serial.printf("엔코더 입력 활성 (L=%d/%d, R=%d/%d, pullup=%d)\n",
      ENC_L_A_PIN, ENC_L_B_PIN, ENC_R_A_PIN, ENC_R_B_PIN, RC_ENCODER_USE_PULLUP);
#else
  Serial.println("엔코더 입력 비활성");
#endif
}

void update() {
#if RC_ENCODER_ENABLE
  const uint32_t now = millis();
  const uint32_t elapsedMs = now - lastSampleMs;
  if (elapsedMs < kSampleWindowMs) return;
  lastSampleMs = now;

  int32_t dl = 0;
  int32_t dr = 0;
  portENTER_CRITICAL(&encoderMux);
  dl = leftCount;
  dr = rightCount;
  leftCount = 0;
  rightCount = 0;
  portEXIT_CRITICAL(&encoderMux);

  if (dl != 0 || dr != 0) lastPulseMs = now;

  const float minutes = static_cast<float>(elapsedMs) / 60000.0f;
  const float lRpm = (static_cast<float>(dl) / kCountsPerWheelRev) / minutes;
  const float rRpm = (static_cast<float>(dr) / kCountsPerWheelRev) / minutes;

  measuredLeftRpm = clampRpm(lRpm);
  measuredRightRpm = clampRpm(rRpm);

  const float avgAbsRpm = (fabsf(lRpm) + fabsf(rRpm)) * 0.5f;
  measuredSpeedKmh = avgAbsRpm * kWheelCircumferenceM * 60.0f / 1000.0f;
#endif
}

int16_t leftRpm() { return measuredLeftRpm; }
int16_t rightRpm() { return measuredRightRpm; }
float vehicleSpeedKmh() { return measuredSpeedKmh; }
uint32_t lastPulseMillis() { return lastPulseMs; }
}  // namespace Encoder
