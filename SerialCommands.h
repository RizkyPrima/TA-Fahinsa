#pragma once
#include <Arduino.h>

bool setParamByName(String name, float value);
void resetFuzzyParams();
void resetCalibration();

void processSerialCommands();
void handleCommand(String line);

bool mulaiRampV(String args);
bool mulaiRampI(String args);
void updateRamps();
