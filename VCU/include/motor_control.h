#pragma once
#include <Arduino.h>

namespace MotorControl {
void begin();
void stop();
void update(uint8_t throttlePercent, uint8_t brakePercent, char gear);
bool isStopped();
bool isOutputEnabled();
uint8_t appliedThrottlePercent();
bool hasFault();
}
