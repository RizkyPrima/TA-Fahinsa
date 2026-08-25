#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <ESPAsyncWebServer.h>

#define VOLTAGE_PIN    34
#define CURRENT_PIN    35
#define RELAY_PIN      26
#define WIFI_RESET_PIN 0
#define WDT_TIMEOUT_S  5

extern const char* PROJECT_TITLE;
extern const char* PROJECT_AUTHOR;
extern const char* PROJECT_PRODI;
extern const char* PROJECT_UNIV;

extern String apSsid, apPass;

extern float CAL_V_SLOPE, CAL_V_OFFSET;
extern float ACS712_SENSITIVITY_mV_PER_A, CAL_I_SLOPE, CAL_I_OFFSET;

extern float V_RENDAH_0, V_RENDAH_1;
extern float V_NORMAL_LOW, V_NORMAL_MID, V_NORMAL_HIGH;
extern float V_TINGGI_0, V_TINGGI_1;
extern float I_KECIL_0, I_KECIL_1;
extern float I_SEDANG_LOW, I_SEDANG_MID, I_SEDANG_HIGH;
extern float I_BESAR_0, I_BESAR_1;
extern float TH_AMAN_MAX, TH_WASPADA_MAX;

extern bool RELAY_ACTIVE_LOW;
extern unsigned long READ_INTERVAL_MS, LOG_INTERVAL_MS;

extern const float V_MIN_VALID, V_MAX_VALID;
extern const float I_MIN_VALID, I_MAX_VALID;
extern const float I_LEAKAGE_THRESHOLD;
extern const float ADC_VREF_mV;
extern const int   SAMPLE_WINDOW;

struct TunableParam { const char* name; float* ptr; float defaultVal; const char* nvsKey; };
extern TunableParam paramTable[];
extern const int PARAM_COUNT;

extern SemaphoreHandle_t dataMutex;
extern TaskHandle_t sensorTaskHandle;
extern TaskHandle_t networkTaskHandle;
#define LOCK()   xSemaphoreTake(dataMutex, portMAX_DELAY)
#define UNLOCK() xSemaphoreGive(dataMutex)

extern float voltageOffsetADC_mV, currentOffsetADC_mV;
extern float energiSemuAkumulasi_VAh;
extern unsigned long lastEnergyMillis;
extern bool sensorDataValid;

extern float lastV, lastI, lastS, lastFuzzy;
extern String lastStatus;
extern bool lastRelay, lastLeak;
extern float lastVadcRaw, lastIadcRaw;

extern bool  simModeActive;
extern float simVoltage, simCurrent;

extern bool  rampVActive;
extern float rampVCurrent, rampVEnd, rampVStep;
extern unsigned long rampVIntervalMs, rampVLastStep;

extern bool  rampIActive;
extern float rampICurrent, rampIEnd, rampIStep;
extern unsigned long rampIIntervalMs, rampILastStep;

extern String serialBuffer;

extern AsyncWebServer server;
