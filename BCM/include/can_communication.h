#pragma once
#include <Arduino.h>

namespace CanCommunication {
void begin();
void update();
bool isReady();
bool receivedBodyCommand();
bool isTimedOut(uint32_t timeoutMs);
uint32_t lastCommandMillis();
bool brakeCommand();
bool leftCommand();
bool rightCommand();
bool hazardCommand();
}
