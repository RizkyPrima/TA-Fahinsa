#pragma once
#include <Arduino.h>

float muRendahV(float V);
float muNormalV(float V);
float muTinggiV(float V);
float muKecilI(float I);
float muSedangI(float I);
float muBesarI(float I);

float hitungFuzzySugeno(float V, float I);

String klasifikasiStatus(float z);
