#include <Arduino.h>
#include "lighting.h"
#include "can_communication.h"

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nBCM 시작");
  Lighting::begin();
  CanCommunication::begin();
}
void loop() {
  CanCommunication::update();
  if (CanCommunication::receivedBodyCommand()) {
    Lighting::update(CanCommunication::brakeCommand(), CanCommunication::leftCommand(),
        CanCommunication::rightCommand(), CanCommunication::hazardCommand());
  }
  delay(1);
}
