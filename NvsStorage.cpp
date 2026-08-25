#include "NvsStorage.h"
#include "Globals.h"
#include <Preferences.h>

static Preferences prefs;
static const char* NVS_NAMESPACE = "emscfg";

void loadConfigFromNVS(bool forceReset) {
  prefs.begin(NVS_NAMESPACE, false);

  if (forceReset) {
    Serial.println(F("Tombol reset ditekan -> menghapus semua konfigurasi NVS..."));
    prefs.clear();
  }

  apSsid = prefs.getString("ap_ssid", apSsid);
  apPass = prefs.getString("ap_pass", apPass);

  CAL_V_SLOPE  = prefs.getFloat("cvs", CAL_V_SLOPE);
  CAL_V_OFFSET = prefs.getFloat("cvo", CAL_V_OFFSET);
  ACS712_SENSITIVITY_mV_PER_A = prefs.getFloat("csens", ACS712_SENSITIVITY_mV_PER_A);
  CAL_I_SLOPE  = prefs.getFloat("cis", CAL_I_SLOPE);
  CAL_I_OFFSET = prefs.getFloat("cio", CAL_I_OFFSET);

  RELAY_ACTIVE_LOW = prefs.getBool("rly_lo", RELAY_ACTIVE_LOW);
  READ_INTERVAL_MS = prefs.getULong("read_ms", READ_INTERVAL_MS);
  LOG_INTERVAL_MS  = prefs.getULong("log_ms", LOG_INTERVAL_MS);

  for (int i = 0; i < PARAM_COUNT; i++) {
    *paramTable[i].ptr = prefs.getFloat(paramTable[i].nvsKey, paramTable[i].defaultVal);
  }

  Serial.println(F("Konfigurasi dimuat dari NVS."));
}

void saveCalibrationToNVS() {
  prefs.putFloat("cvs", CAL_V_SLOPE);
  prefs.putFloat("cvo", CAL_V_OFFSET);
  prefs.putFloat("csens", ACS712_SENSITIVITY_mV_PER_A);
  prefs.putFloat("cis", CAL_I_SLOPE);
  prefs.putFloat("cio", CAL_I_OFFSET);
}

void saveFuzzyParamsToNVS() {
  for (int i = 0; i < PARAM_COUNT; i++) {
    prefs.putFloat(paramTable[i].nvsKey, *paramTable[i].ptr);
  }
}

void saveGeneralSettingsToNVS() {
  prefs.putBool("rly_lo", RELAY_ACTIVE_LOW);
  prefs.putULong("read_ms", READ_INTERVAL_MS);
  prefs.putULong("log_ms", LOG_INTERVAL_MS);
}

void saveApCredentialsToNVS() {
  prefs.putString("ap_ssid", apSsid);
  prefs.putString("ap_pass", apPass);
}
