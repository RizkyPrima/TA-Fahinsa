#pragma once

void setRelay(bool on);
float readRMS(int pin, float offset_mV);
void calibrateOffsets();
