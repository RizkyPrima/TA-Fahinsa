#include "RtosTasks.h"
#include "Globals.h"
#include "Sensors.h"
#include "FuzzyLogic.h"
#include "HistoryBuffer.h"
#include "SerialCommands.h"
#include <esp_task_wdt.h>

void setupWatchdog() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t twdt_config = {
    .timeout_ms = WDT_TIMEOUT_S * 1000,
    .idle_core_mask = 0,
    .trigger_panic = true
  };
  esp_task_wdt_reconfigure(&twdt_config);
#else
  esp_task_wdt_init(WDT_TIMEOUT_S, true);
#endif
  Serial.printf("Task Watchdog aktif, timeout %ds.\n", WDT_TIMEOUT_S);
}

void sensorFuzzyTask(void *parameter) {
  esp_task_wdt_add(NULL);
  unsigned long lastLogMillis = millis();
  TickType_t lastWake = xTaskGetTickCount();

  for (;;) {
    unsigned long now = millis();
    float Vrms, Irms;
    bool simActiveNow;

    LOCK();
    simActiveNow = simModeActive;
    if (simActiveNow) { Vrms = simVoltage; Irms = simCurrent; }
    UNLOCK();

    float vAdcRaw = 0, iAdcRaw = 0;
    if (!simActiveNow) {

      vAdcRaw = readRMS(VOLTAGE_PIN, voltageOffsetADC_mV);
      iAdcRaw = readRMS(CURRENT_PIN, currentOffsetADC_mV);
      Vrms = CAL_V_SLOPE * vAdcRaw + CAL_V_OFFSET;
      Irms = ((iAdcRaw / ACS712_SENSITIVITY_mV_PER_A) * CAL_I_SLOPE) + CAL_I_OFFSET;
      if (Irms < 0) Irms = 0;
    }

    bool valid = simActiveNow || (Vrms >= V_MIN_VALID && Vrms <= V_MAX_VALID &&
                                    Irms >= I_MIN_VALID && Irms <= I_MAX_VALID);

    float dayaSemu_VA = Vrms * Irms;
    float dt_jam = (now - lastEnergyMillis) / 3600000.0;
    lastEnergyMillis = now;

    float fuzzyOutput = 0;
    String statusFuzzy = "GANGGUAN";
    bool relayOn = false;

    if (valid) {
      fuzzyOutput = hitungFuzzySugeno(Vrms, Irms);
      statusFuzzy = klasifikasiStatus(fuzzyOutput);
      relayOn = (fuzzyOutput < TH_WASPADA_MAX);
    }
    setRelay(relayOn);

    bool leak = (!relayOn && valid && Irms > I_LEAKAGE_THRESHOLD);

    LOCK();
    if (valid) energiSemuAkumulasi_VAh += dayaSemu_VA * dt_jam;
    lastV = Vrms; lastI = Irms; lastS = dayaSemu_VA; lastFuzzy = fuzzyOutput;
    lastStatus = statusFuzzy; lastRelay = relayOn; lastLeak = leak;
    lastVadcRaw = vAdcRaw; lastIadcRaw = iAdcRaw;
    sensorDataValid = valid;

    if (now - lastLogMillis >= LOG_INTERVAL_MS) {
      lastLogMillis = now;
      uint8_t code = 3;
      if (statusFuzzy == "AMAN") code = 0;
      else if (statusFuzzy == "WASPADA") code = 1;
      else if (statusFuzzy == "BAHAYA") code = 2;
      logToHistory(now, Vrms, Irms, dayaSemu_VA, energiSemuAkumulasi_VAh, fuzzyOutput, code, relayOn, leak);
    }
    UNLOCK();

    Serial.printf("[Core1] %s V=%.2fV I=%.3fA S=%.2fVA Fuzzy=%.2f %s Relay=%s%s\n",
                  simActiveNow ? "[SIM]" : "[REAL]", Vrms, Irms, dayaSemu_VA, fuzzyOutput,
                  statusFuzzy.c_str(), relayOn ? "ON" : "OFF", leak ? " [!]LEAK" : "");

    esp_task_wdt_reset();
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(READ_INTERVAL_MS));
  }
}

void networkTask(void *parameter) {
  esp_task_wdt_add(NULL);
  for (;;) {
    processSerialCommands();
    updateRamps();
    esp_task_wdt_reset();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}
