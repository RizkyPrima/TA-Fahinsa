#include "SerialCommands.h"
#include "Globals.h"
#include "NvsStorage.h"

bool setParamByName(String name, float value) {
  name.toUpperCase();
  for (int i = 0; i < PARAM_COUNT; i++) {
    if (name == paramTable[i].name) { *paramTable[i].ptr = value; return true; }
  }
  return false;
}

void resetFuzzyParams() {
  for (int i = 0; i < PARAM_COUNT; i++) *paramTable[i].ptr = paramTable[i].defaultVal;
  saveFuzzyParamsToNVS();
}

void resetCalibration() {
  CAL_V_SLOPE = 0.1650; CAL_V_OFFSET = 0.0;
  ACS712_SENSITIVITY_mV_PER_A = 185.0; CAL_I_SLOPE = 1.0; CAL_I_OFFSET = 0.0;
  saveCalibrationToNVS();
}

void processSerialCommands() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (serialBuffer.length() > 0) { handleCommand(serialBuffer); serialBuffer = ""; }
    } else {
      serialBuffer += c;
    }
  }
}

void handleCommand(String line) {
  line.trim();
  String upper = line;
  upper.toUpperCase();

  LOCK();
  if (upper == "HELP") {
    Serial.println(F("SIM ON/OFF | SETV <v> | SETI <a> | RAMPV a b step ms | RAMPI a b step ms"));
    Serial.println(F("RAMPSTOP | SET <PARAM> <val> | SHOWPARAM | RESETPARAM"));
  } else if (upper == "SIM ON") {
    simModeActive = true; Serial.println(F("Simulasi AKTIF"));
  } else if (upper == "SIM OFF") {
    simModeActive = false; rampVActive = false; rampIActive = false;
    Serial.println(F("Simulasi NONAKTIF"));
  } else if (upper.startsWith("SETV ")) {
    simModeActive = true; simVoltage = line.substring(5).toFloat(); rampVActive = false;
  } else if (upper.startsWith("SETI ")) {
    simModeActive = true; simCurrent = line.substring(5).toFloat(); rampIActive = false;
  } else if (upper.startsWith("RAMPV ")) {
    mulaiRampV(line.substring(6));
  } else if (upper.startsWith("RAMPI ")) {
    mulaiRampI(line.substring(6));
  } else if (upper == "RAMPSTOP") {
    rampVActive = false; rampIActive = false;
  } else if (upper == "SHOWPARAM") {
    for (int i = 0; i < PARAM_COUNT; i++)
      Serial.printf("  %-14s = %.2f\n", paramTable[i].name, *paramTable[i].ptr);
  } else if (upper == "RESETPARAM") {
    resetFuzzyParams(); Serial.println(F("Parameter fuzzy direset ke default."));
  } else if (upper.startsWith("SET ")) {
    int sp1 = line.indexOf(' '); int sp2 = line.indexOf(' ', sp1 + 1);
    if (sp2 > 0) setParamByName(line.substring(sp1 + 1, sp2), line.substring(sp2 + 1).toFloat());
  } else {
    Serial.println(F("Perintah tidak dikenali. Ketik HELP."));
  }
  UNLOCK();
}

bool mulaiRampV(String args) {
  float a, b, step; unsigned long interval;
  if (sscanf(args.c_str(), "%f %f %f %lu", &a, &b, &step, &interval) == 4) {
    simModeActive = true;
    rampVCurrent = a; rampVEnd = b;
    rampVStep = (b >= a) ? fabs(step) : -fabs(step);
    rampVIntervalMs = interval; rampVLastStep = millis(); rampVActive = true; simVoltage = a;
    return true;
  }
  return false;
}
bool mulaiRampI(String args) {
  float a, b, step; unsigned long interval;
  if (sscanf(args.c_str(), "%f %f %f %lu", &a, &b, &step, &interval) == 4) {
    simModeActive = true;
    rampICurrent = a; rampIEnd = b;
    rampIStep = (b >= a) ? fabs(step) : -fabs(step);
    rampIIntervalMs = interval; rampILastStep = millis(); rampIActive = true; simCurrent = a;
    return true;
  }
  return false;
}

void updateRamps() {
  unsigned long now = millis();
  LOCK();
  if (rampVActive && (now - rampVLastStep >= rampVIntervalMs)) {
    rampVLastStep = now; rampVCurrent += rampVStep;
    bool done = (rampVStep >= 0) ? (rampVCurrent >= rampVEnd) : (rampVCurrent <= rampVEnd);
    if (done) { rampVCurrent = rampVEnd; rampVActive = false; }
    simVoltage = rampVCurrent;
  }
  if (rampIActive && (now - rampILastStep >= rampIIntervalMs)) {
    rampILastStep = now; rampICurrent += rampIStep;
    bool done = (rampIStep >= 0) ? (rampICurrent >= rampIEnd) : (rampICurrent <= rampIEnd);
    if (done) { rampICurrent = rampIEnd; rampIActive = false; }
    simCurrent = rampICurrent;
  }
  UNLOCK();
}
