#include "lighting.h"

#ifndef RC_LED_OUTPUT_ENABLE
#define RC_LED_OUTPUT_ENABLE 1
#endif
#ifndef LED_BRAKE_PIN
#define LED_BRAKE_PIN 25
#endif
#ifndef LED_LEFT_PIN
#define LED_LEFT_PIN 26
#endif
#ifndef LED_RIGHT_PIN
#define LED_RIGHT_PIN 27
#endif

namespace {
constexpr uint32_t kBlinkIntervalMs = 500;

bool brakeOn = false;
bool leftCmd = false;
bool rightCmd = false;
bool hazardCmd = false;
bool blinkPhaseOn = false;
uint32_t lastBlinkMs = 0;

void writeOutputs(bool brakeLed, bool leftLed, bool rightLed) {
#if RC_LED_OUTPUT_ENABLE
  digitalWrite(LED_BRAKE_PIN, brakeLed ? HIGH : LOW);
  digitalWrite(LED_LEFT_PIN, leftLed ? HIGH : LOW);
  digitalWrite(LED_RIGHT_PIN, rightLed ? HIGH : LOW);
#else
  (void)brakeLed; (void)leftLed; (void)rightLed;
#endif
}
}  // namespace

namespace Lighting {
void begin() {
  brakeOn = leftCmd = rightCmd = hazardCmd = false;
  blinkPhaseOn = false;
  lastBlinkMs = millis();

#if RC_LED_OUTPUT_ENABLE
  pinMode(LED_BRAKE_PIN, OUTPUT);
  pinMode(LED_LEFT_PIN, OUTPUT);
  pinMode(LED_RIGHT_PIN, OUTPUT);
  writeOutputs(false, false, false);
  Serial.printf("BCM LED 출력 활성 (브레이크=GPIO%d, 좌=GPIO%d, 우=GPIO%d)\n",
      LED_BRAKE_PIN, LED_LEFT_PIN, LED_RIGHT_PIN);
#else
  Serial.println("BCM LED 출력 비활성");
#endif
}

void update(bool brake, bool left, bool right, bool hazard) {
  const bool wasBlinking = leftCmd || rightCmd || hazardCmd;
  const bool isBlinking = left || right || hazard;

  brakeOn = brake;
  leftCmd = left;
  rightCmd = right;
  hazardCmd = hazard;

  const uint32_t now = millis();
  if (!isBlinking) {
    blinkPhaseOn = false;
    lastBlinkMs = now;
  } else if (!wasBlinking) {
    // 깜빡이/비상등이 새로 켜질 때 즉시 점등하여 응답성을 높입니다.
    blinkPhaseOn = true;
    lastBlinkMs = now;
  } else if (now - lastBlinkMs >= kBlinkIntervalMs) {
    lastBlinkMs = now;
    blinkPhaseOn = !blinkPhaseOn;
  }

  // 비상등 우선: 비상등이 켜지면 좌·우 LED를 동시 점멸합니다.
  const bool leftOut = blinkPhaseOn && (hazardCmd || leftCmd);
  const bool rightOut = blinkPhaseOn && (hazardCmd || rightCmd);
  writeOutputs(brakeOn, leftOut, rightOut);
}

void setSafeOff() {
  brakeOn = leftCmd = rightCmd = hazardCmd = false;
  blinkPhaseOn = false;
  writeOutputs(false, false, false);
}

bool brakeActive() { return brakeOn; }
}  // namespace Lighting
