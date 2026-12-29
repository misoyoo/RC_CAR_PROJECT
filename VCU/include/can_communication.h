#pragma once
#include <Arduino.h>
namespace CanCommunication {
void begin();
void update();
bool isReady();
void sendVehicleData(uint16_t speedCentiKmh, int16_t leftRpm, int16_t rightRpm);
void sendGear(char gear);
void sendBodyCommand(bool brake, bool left, bool right, bool hazard);
}
