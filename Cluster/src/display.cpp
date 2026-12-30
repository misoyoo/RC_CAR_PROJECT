#include "display.h"

#ifndef LCD_POWER_PIN
#define LCD_POWER_PIN 15
#endif
#ifndef LCD_BL_PIN
#define LCD_BL_PIN 38
#endif

namespace {
uint32_t lastPrintMs = 0;
}  // namespace

namespace Display {
void begin() {
  // T-Display-S3 외부 5V/배터리 전원 구동 시 LCD 전원을 활성화합니다.
  pinMode(LCD_POWER_PIN, OUTPUT);
  digitalWrite(LCD_POWER_PIN, HIGH);
  pinMode(LCD_BL_PIN, OUTPUT);
  digitalWrite(LCD_BL_PIN, HIGH);
  Serial.println("Cluster 디스플레이 전원 활성 (TFT_eSPI UI 연동 대기 - 시리얼 출력 모드)");
}

void render(float speedKmh, int16_t leftRpm, int16_t rightRpm, char gear, bool commError) {
  const uint32_t now = millis();
  if (now - lastPrintMs < 250) return;
  lastPrintMs = now;

  if (commError) {
    Serial.println("[Cluster] CAN 통신 이상 (신호 대기/시간 초과)");
  } else {
    Serial.printf("[Cluster] 속도=%.2f km/h | 좌RPM=%d | 우RPM=%d | 기어=%c\n",
        speedKmh, leftRpm, rightRpm, gear);
  }
}
}  // namespace Display
