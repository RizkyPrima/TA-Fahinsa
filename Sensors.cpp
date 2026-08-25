#include "Sensors.h"
#include "Globals.h"

void setRelay(bool on) {
  bool level = RELAY_ACTIVE_LOW ? !on : on;
  digitalWrite(RELAY_PIN, level ? HIGH : LOW);
}

float readRMS(int pin, float offset_mV) {
  double sumSquares = 0;
  for (int i = 0; i < SAMPLE_WINDOW; i++) {
    int raw = analogRead(pin);
    float mV = raw * (ADC_VREF_mV / 4095.0);
    float dv = mV - offset_mV;
    sumSquares += (double)dv * dv;
  }
  return sqrt(sumSquares / SAMPLE_WINDOW);
}

void calibrateOffsets() {
  const int N = 2000;
  double sumV = 0, sumI = 0;
  for (int i = 0; i < N; i++) {
    sumV += analogRead(VOLTAGE_PIN) * (ADC_VREF_mV / 4095.0);
    sumI += analogRead(CURRENT_PIN) * (ADC_VREF_mV / 4095.0);
    delayMicroseconds(100);
  }
  voltageOffsetADC_mV = sumV / N;
  currentOffsetADC_mV = sumI / N;
}
