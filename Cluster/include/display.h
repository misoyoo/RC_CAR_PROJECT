#pragma once
#include <Arduino.h>

namespace Display {
void begin();
void render(uint16_t speedCentiKmh, int16_t leftRpm, int16_t rightRpm, char gear, bool commError);
}
