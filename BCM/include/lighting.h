#pragma once
#include <Arduino.h>

namespace Lighting {
void begin();
void update(bool brake, bool left, bool right, bool hazard);
void setSafeOff();
bool brakeActive();
}
