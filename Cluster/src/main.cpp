#include <Arduino.h>
#include "can_communication.h"
#include "display.h"

namespace {
constexpr uint32_t kCanTimeoutMs = 1000;
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nCluster 시작 (LILYGO T-Display-S3)");
  Display::begin();
  CanCommunication::begin();
}

void loop() {
  CanCommunication::update();
#if !RC_TWAI_LOOPBACK
  const bool commError = !CanCommunication::isReady() || CanCommunication::isTimedOut(kCanTimeoutMs);
  Display::render(
      CanCommunication::vehicleSpeedKmh(),
      CanCommunication::leftRpm(),
      CanCommunication::rightRpm(),
      CanCommunication::gear(),
      commError);
#endif
  delay(10);
}
