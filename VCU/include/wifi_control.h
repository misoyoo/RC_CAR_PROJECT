#pragma once
#include <Arduino.h>

namespace WifiControl {
void begin();
void update();
bool isClientConnected();
uint32_t lastCommandMillis();
uint8_t throttlePercent();
uint8_t brakePercent();
char gear();
bool leftSignal();
bool rightSignal();
bool hazardSignal();
bool emergencyStop();
}
