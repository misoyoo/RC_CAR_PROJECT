#include <Arduino.h>
#include "lighting.h"
#include "can_communication.h"

namespace {
constexpr uint32_t kCanTimeoutMs = 1000;
bool wasTimedOut = false;
uint8_t lastFlags = 0xFF;
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nBCM 시작 (ESP32-WROOM-32D)");
  Lighting::begin();
  CanCommunication::begin();
}

void loop() {
  CanCommunication::update();
#if !RC_TWAI_LOOPBACK
  if (CanCommunication::isReady()) {
    const bool timedOut = CanCommunication::isTimedOut(kCanTimeoutMs);
    if (timedOut) {
      if (!wasTimedOut && CanCommunication::receivedBodyCommand()) {
        Serial.println("BCM CAN 오류: 0x102 수신 시간 초과 (>1000ms), 안전 소등");
      }
      wasTimedOut = true;
      Lighting::setSafeOff();
    } else {
      if (wasTimedOut) {
        Serial.println("BCM CAN 복구: 0x102 정상 수신");
      }
      wasTimedOut = false;
      const bool brake = CanCommunication::brakeCommand();
      const bool left = CanCommunication::leftCommand();
      const bool right = CanCommunication::rightCommand();
      const bool hazard = CanCommunication::hazardCommand();
      Lighting::update(brake, left, right, hazard);

      const uint8_t flags = (brake ? 0x01 : 0) | (left ? 0x02 : 0) |
                            (right ? 0x04 : 0) | (hazard ? 0x08 : 0);
      if (flags != lastFlags) {
        lastFlags = flags;
        Serial.printf("BCM 조명 상태: 브레이크=%u 좌=%u 우=%u 비상=%u\n",
            brake, left, right, hazard);
      }
    }
  }
#endif
  delay(1);
}
