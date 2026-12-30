#include "display.h"
#include <Arduino_GFX_Library.h>

#ifndef LCD_POWER_PIN
#define LCD_POWER_PIN 15
#endif
#ifndef LCD_BL_PIN
#define LCD_BL_PIN 38
#endif

namespace {
// LILYGO T-Display-S3 (ESP32-S3R8) 내장 1.9" ST7789 8-bit 병렬 인터페이스 고정 핀
Arduino_DataBus* bus = new Arduino_ESP32PAR8Q(
    7 /* DC */, 6 /* CS */, 8 /* WR */, 9 /* RD */,
    39, 40, 41, 42, 45, 46, 47, 48);
Arduino_GFX* gfx = new Arduino_ST7789(
    bus, 5 /* RST */, 0 /* rotation */, true /* IPS */, 170, 320, 35, 0, 35, 0);

constexpr uint16_t kColorBlack = 0x0000;
constexpr uint16_t kColorWhite = 0xFFFF;
constexpr uint16_t kColorHeader = 0x10A2;
constexpr uint16_t kColorOk = 0x04A0;
constexpr uint16_t kColorErr = 0xD800;
constexpr uint16_t kColorSpeed = 0x5E7F;
constexpr uint16_t kColorMuted = 0xBDF7;
constexpr uint16_t kColorGearR = 0x8000;
constexpr uint16_t kColorGearD = 0x0012;
constexpr uint16_t kColorGearPN = 0x2124;
constexpr uint16_t kColorYellow = 0xFFE0;

bool displayReady = false;
bool hasLastValues = false;
uint16_t lastSpeedCenti = 0;
int16_t lastLeftRpm = 0;
int16_t lastRightRpm = 0;
char lastGear = '?';
bool lastCommError = true;
uint32_t lastSerialMs = 0;
}  // namespace

namespace Display {
void begin() {
  // 외부 5V/배터리 전원 구동 시 LCD 전원을 활성화합니다.
  pinMode(LCD_POWER_PIN, OUTPUT);
  digitalWrite(LCD_POWER_PIN, HIGH);
  pinMode(LCD_BL_PIN, OUTPUT);
  digitalWrite(LCD_BL_PIN, HIGH);

  if (!gfx->begin()) {
    Serial.println("Cluster ST7789 LCD 초기화 실패");
    return;
  }
  displayReady = true;
  gfx->setRotation(1);  // 가로 320x170
  gfx->fillScreen(kColorBlack);

  // 상단 고정 헤더
  gfx->fillRect(0, 0, 320, 32, kColorHeader);
  gfx->setTextColor(kColorWhite);
  gfx->setTextSize(2);
  gfx->setCursor(10, 8);
  gfx->print("RC CAR CLUSTER");
  Serial.println("Cluster ST7789 LCD 초기화 완료 (320x170)");
}

void render(float speedKmh, int16_t leftRpm, int16_t rightRpm, char gear, bool commError) {
  const uint16_t speedCenti = static_cast<uint16_t>(
      constrain(speedKmh * 100.0f, 0.0f, 65535.0f));

  const bool changed = !hasLastValues ||
      speedCenti != lastSpeedCenti ||
      leftRpm != lastLeftRpm ||
      rightRpm != lastRightRpm ||
      gear != lastGear ||
      commError != lastCommError;

  const uint32_t now = millis();
  if (changed || now - lastSerialMs >= 1000) {
    lastSerialMs = now;
    if (commError) {
      Serial.println("[Cluster] CAN WAIT (신호 대기/시간 초과)");
    } else {
      Serial.printf("[Cluster] 속도=%u.%02u km/h | 좌RPM=%d | 우RPM=%d | 기어=%c\n",
          speedCenti / 100, speedCenti % 100, leftRpm, rightRpm, gear);
    }
  }

  if (!displayReady || !changed) return;

  hasLastValues = true;
  lastSpeedCenti = speedCenti;
  lastLeftRpm = leftRpm;
  lastRightRpm = rightRpm;
  lastGear = gear;
  lastCommError = commError;

  // 상단 우측 CAN 상태 배지
  const uint16_t statusBg = commError ? kColorErr : kColorOk;
  gfx->fillRoundRect(204, 4, 110, 24, 5, statusBg);
  gfx->setTextColor(kColorWhite);
  gfx->setTextSize(2);
  gfx->setCursor(commError ? 217 : 223, 8);
  gfx->print(commError ? "CAN ERR" : "CAN OK");

  // 본문 영역 부분 갱신 (깜빡임 최소화)
  gfx->fillRect(0, 34, 320, 136, kColorBlack);

  // 좌측: 속도 및 좌/우 RPM
  gfx->setTextColor(kColorSpeed);
  gfx->setTextSize(3);
  gfx->setCursor(12, 46);
  gfx->printf("%u.%02u", speedCenti / 100, speedCenti % 100);
  gfx->setTextSize(2);
  gfx->setTextColor(kColorMuted);
  gfx->print(" km/h");

  gfx->setTextColor(kColorWhite);
  gfx->setTextSize(2);
  gfx->setCursor(12, 94);
  gfx->printf("L RPM: %d", leftRpm);
  gfx->setCursor(12, 126);
  gfx->printf("R RPM: %d", rightRpm);

  // 우측: 대형 기어 박스
  const uint16_t gearBg = (gear == 'R') ? kColorGearR : (gear == 'D') ? kColorGearD : kColorGearPN;
  gfx->fillRoundRect(224, 48, 84, 100, 10, gearBg);
  gfx->drawRoundRect(224, 48, 84, 100, 10, kColorWhite);
  gfx->setTextColor(kColorMuted);
  gfx->setTextSize(1);
  gfx->setCursor(254, 58);
  gfx->print("GEAR");
  gfx->setTextColor(kColorYellow);
  gfx->setTextSize(5);
  gfx->setCursor(251, 82);
  gfx->print(gear);
}
}  // namespace Display
