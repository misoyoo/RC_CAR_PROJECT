#pragma once
#include <Arduino.h>

namespace CanCommunication {
void begin();
void update();
bool isReady();
bool hasReceivedData();
bool isTimedOut(uint32_t timeoutMs);
uint16_t speedCentiKmh();
float vehicleSpeedKmh();
int16_t leftRpm();
int16_t rightRpm();
char gear();
}
