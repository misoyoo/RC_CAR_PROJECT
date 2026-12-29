#pragma once
#include <Arduino.h>
namespace CanCommunication {
void begin();
void update();
bool isReady();
bool receivedBodyCommand();
bool brakeCommand();
bool leftCommand();
bool rightCommand();
bool hazardCommand();
}
