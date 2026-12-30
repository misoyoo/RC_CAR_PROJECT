#pragma once
#include <Arduino.h>

namespace Encoder {
void begin();
void update();
int16_t leftRpm();
int16_t rightRpm();
float vehicleSpeedKmh();
uint32_t lastPulseMillis();
}
