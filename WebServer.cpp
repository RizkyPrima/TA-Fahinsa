#include "WebServer.h"
#include "Globals.h"
#include "HistoryBuffer.h"
#include "NvsStorage.h"
#include "SerialCommands.h"
#include <LittleFS.h>

void setupAccessPoint() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(apSsid.c_str(), apPass.c_str());
}

static String buildDataJSON() {
  LOCK();
  char buf[400];
  snprintf(buf, sizeof(buf),
    "{\"v\":%.3f,\"i\":%.4f,\"s\":%.3f,\"e\":%.5f,\"fuzzy\":%.2f,\"status\":\"%s\","
    "\"relay\":%s,\"leak\":%s,\"sim\":%s,\"vadc\":%.2f,\"iadc\":%.2f,\"t\":%lu}",
    lastV, lastI, lastS, energiSemuAkumulasi_VAh, lastFuzzy, lastStatus.c_str(),
    lastRelay ? "true" : "false", lastLeak ? "true" : "false",
    simModeActive ? "true" : "false", lastVadcRaw, lastIadcRaw, millis());
  UNLOCK();
  return String(buf);
}

static String buildHistoryJSON(int n) {
  LOCK();
  if (n > historyCount) n = historyCount;
  int startIdx = historyCount - n;
  String s = "{\"v\":[";
  for (int i = 0; i < n; i++) {
    LogEntry &e = historyBuf[historyChronoIndex(startIdx + i)];
    s += String(e.V, 2); if (i < n - 1) s += ",";
  }
  s += "],\"i\":[";
  for (int i = 0; i < n; i++) {
    LogEntry &e = historyBuf[historyChronoIndex(startIdx + i)];
    s += String(e.I, 3); if (i < n - 1) s += ",";
  }
  s += "]}";
  UNLOCK();
  return s;
}

static String buildConfigJSON() {
  LOCK();
  String s = "{";
  s += "\"author\":\"" + String(PROJECT_AUTHOR) + "\",\"prodi\":\"" + String(PROJECT_PRODI) + "\",\"univ\":\"" + String(PROJECT_UNIV) + "\",";
  s += "\"cvs\":" + String(CAL_V_SLOPE, 6) + ",\"cvo\":" + String(CAL_V_OFFSET, 4) + ",";
  s += "\"csens\":" + String(ACS712_SENSITIVITY_mV_PER_A, 2) + ",\"cis\":" + String(CAL_I_SLOPE, 4) + ",\"cio\":" + String(CAL_I_OFFSET, 4) + ",";
  s += "\"rly_lo\":" + String(RELAY_ACTIVE_LOW ? 1 : 0) + ",\"read_ms\":" + String(READ_INTERVAL_MS) + ",\"log_ms\":" + String(LOG_INTERVAL_MS) + ",";
  s += "\"ap_ssid\":\"" + apSsid + "\",\"ap_pass\":\"" + apPass + "\",";
  s += "\"fs_used\":" + String(LittleFS.usedBytes() / 1024) + ",\"fs_total\":" + String(LittleFS.totalBytes() / 1024) + ",";
  s += "\"free_heap\":" + String(ESP.getFreeHeap() / 1024) + ",\"psram\":" + String(psramFound() ? "true" : "false") + ",";
  s += "\"hist_backend\":\"" + String(usingPSRAM ? "PSRAM" : "heap") + "\",";
  s += "\"params\":{";
  for (int i = 0; i < PARAM_COUNT; i++) {
    s += "\"" + String(paramTable[i].name) + "\":" + String(*paramTable[i].ptr, 2);
    if (i < PARAM_COUNT - 1) s += ",";
  }
  s += "}}";
  UNLOCK();
  return s;
}

void setupWebServer() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(LittleFS, "/dashboard.html", "text/html"); });
  server.on("/kalibrasi", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(LittleFS, "/kalibrasi.html", "text/html"); });
  server.on("/setting", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(LittleFS, "/setting.html", "text/html"); });
  server.on("/uji", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(LittleFS, "/uji.html", "text/html"); });
  server.serveStatic("/style.css", LittleFS, "/style.css");

  server.on("/api/data", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "application/json", buildDataJSON()); });
  server.on("/api/config", HTTP_GET, [](AsyncWebServerRequest *r){ r->send(200, "application/json", buildConfigJSON()); });
  server.on("/api/history", HTTP_GET, [](AsyncWebServerRequest *r){
    int n = 60; if (r->hasParam("n")) n = r->getParam("n")->value().toInt();
    r->send(200, "application/json", buildHistoryJSON(n));
  });

  server.on("/api/export.csv", HTTP_GET, [](AsyncWebServerRequest *r){
    AsyncWebServerResponse *response = r->beginChunkedResponse("text/csv",
      [](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
        static int rowIdx = 0;
        if (index == 0) rowIdx = 0;
        String out;
        LOCK();
        if (rowIdx == 0) {
          out = "waktu_ms,tegangan_V,arus_A,daya_semu_VA,energi_semu_VAh,fuzzy_output,status,relay,leakage\n";
        } else if (rowIdx - 1 < historyCount) {
          LogEntry &e = historyBuf[historyChronoIndex(rowIdx - 1)];
          const char* statusStr[] = {"AMAN", "WASPADA", "BAHAYA", "GANGGUAN"};
          char line[160];
          snprintf(line, sizeof(line), "%lu,%.2f,%.3f,%.2f,%.4f,%.2f,%s,%s,%s\n",
                   (unsigned long)e.t_ms, e.V, e.I, e.S, e.E, e.fuzzy,
                   statusStr[e.status], e.relay ? "ON" : "OFF", e.leak ? "1" : "0");
          out = String(line);
        } else { UNLOCK(); return 0; }
        UNLOCK();
        rowIdx++;
        size_t len = out.length(); if (len > maxLen) len = maxLen;
        memcpy(buffer, out.c_str(), len);
        return len;
      });
    response->addHeader("Content-Disposition", "attachment; filename=histori_ems.csv");
    r->send(response);
  });

  server.on("/api/kalibrasi", HTTP_POST, [](AsyncWebServerRequest *r){
    LOCK();
    if (r->hasParam("cvs", true)) CAL_V_SLOPE = r->getParam("cvs", true)->value().toFloat();
    if (r->hasParam("cvo", true)) CAL_V_OFFSET = r->getParam("cvo", true)->value().toFloat();
    if (r->hasParam("csens", true)) ACS712_SENSITIVITY_mV_PER_A = r->getParam("csens", true)->value().toFloat();
    if (r->hasParam("cis", true)) CAL_I_SLOPE = r->getParam("cis", true)->value().toFloat();
    if (r->hasParam("cio", true)) CAL_I_OFFSET = r->getParam("cio", true)->value().toFloat();
    saveCalibrationToNVS();
    UNLOCK();
    r->send(200, "text/plain", "OK");
  });
  server.on("/api/kalibrasi/reset", HTTP_POST, [](AsyncWebServerRequest *r){
    LOCK(); resetCalibration(); UNLOCK();
    r->send(200, "text/plain", "OK");
  });

  server.on("/api/setting/param", HTTP_POST, [](AsyncWebServerRequest *r){
    LOCK();
    for (int i = 0; i < PARAM_COUNT; i++) {
      if (r->hasParam(paramTable[i].name, true)) {
        *paramTable[i].ptr = r->getParam(paramTable[i].name, true)->value().toFloat();
      }
    }
    saveFuzzyParamsToNVS();
    UNLOCK();
    r->send(200, "text/plain", "OK");
  });
  server.on("/api/setting/param/reset", HTTP_POST, [](AsyncWebServerRequest *r){
    LOCK(); resetFuzzyParams(); UNLOCK();
    r->send(200, "text/plain", "OK");
  });

  server.on("/api/setting/general", HTTP_POST, [](AsyncWebServerRequest *r){
    LOCK();
    if (r->hasParam("rly_lo", true)) RELAY_ACTIVE_LOW = r->getParam("rly_lo", true)->value().toInt() == 1;
    if (r->hasParam("read_ms", true)) READ_INTERVAL_MS = r->getParam("read_ms", true)->value().toInt();
    if (r->hasParam("log_ms", true)) LOG_INTERVAL_MS = r->getParam("log_ms", true)->value().toInt();
    saveGeneralSettingsToNVS();
    UNLOCK();
    r->send(200, "text/plain", "OK");
  });

  server.on("/api/setting/ap", HTTP_POST, [](AsyncWebServerRequest *r){
    LOCK();
    if (r->hasParam("ap_ssid", true)) apSsid = r->getParam("ap_ssid", true)->value();
    if (r->hasParam("ap_pass", true)) apPass = r->getParam("ap_pass", true)->value();
    saveApCredentialsToNVS();
    UNLOCK();
    r->send(200, "text/plain", "OK");
  });
  server.on("/api/restart", HTTP_POST, [](AsyncWebServerRequest *r){
    r->send(200, "text/plain", "Restarting...");
    delay(200);
    ESP.restart();
  });

  server.on("/api/sim/toggle", HTTP_POST, [](AsyncWebServerRequest *r){
    LOCK();
    if (r->hasParam("on", true)) simModeActive = r->getParam("on", true)->value().toInt() == 1;
    if (!simModeActive) { rampVActive = false; rampIActive = false; }
    UNLOCK();
    r->send(200, "text/plain", "OK");
  });
  server.on("/api/sim/setv", HTTP_POST, [](AsyncWebServerRequest *r){
    LOCK();
    if (r->hasParam("v", true)) { simModeActive = true; simVoltage = r->getParam("v", true)->value().toFloat(); rampVActive = false; }
    UNLOCK();
    r->send(200, "text/plain", "OK");
  });
  server.on("/api/sim/seti", HTTP_POST, [](AsyncWebServerRequest *r){
    LOCK();
    if (r->hasParam("i", true)) { simModeActive = true; simCurrent = r->getParam("i", true)->value().toFloat(); rampIActive = false; }
    UNLOCK();
    r->send(200, "text/plain", "OK");
  });
  server.on("/api/sim/rampv", HTTP_POST, [](AsyncWebServerRequest *r){
    if (r->hasParam("a", true) && r->hasParam("b", true) && r->hasParam("step", true) && r->hasParam("ms", true)) {
      LOCK();
      simModeActive = true;
      float a = r->getParam("a", true)->value().toFloat();
      float b = r->getParam("b", true)->value().toFloat();
      float step = r->getParam("step", true)->value().toFloat();
      unsigned long ms = r->getParam("ms", true)->value().toInt();
      rampVCurrent = a; rampVEnd = b; rampVStep = (b >= a) ? fabs(step) : -fabs(step);
      rampVIntervalMs = ms; rampVLastStep = millis(); rampVActive = true; simVoltage = a;
      UNLOCK();
    }
    r->send(200, "text/plain", "OK");
  });
  server.on("/api/sim/rampi", HTTP_POST, [](AsyncWebServerRequest *r){
    if (r->hasParam("a", true) && r->hasParam("b", true) && r->hasParam("step", true) && r->hasParam("ms", true)) {
      LOCK();
      simModeActive = true;
      float a = r->getParam("a", true)->value().toFloat();
      float b = r->getParam("b", true)->value().toFloat();
      float step = r->getParam("step", true)->value().toFloat();
      unsigned long ms = r->getParam("ms", true)->value().toInt();
      rampICurrent = a; rampIEnd = b; rampIStep = (b >= a) ? fabs(step) : -fabs(step);
      rampIIntervalMs = ms; rampILastStep = millis(); rampIActive = true; simCurrent = a;
      UNLOCK();
    }
    r->send(200, "text/plain", "OK");
  });
  server.on("/api/sim/rampstop", HTTP_POST, [](AsyncWebServerRequest *r){
    LOCK(); rampVActive = false; rampIActive = false; UNLOCK();
    r->send(200, "text/plain", "OK");
  });

  server.onNotFound([](AsyncWebServerRequest *r){ r->send(404, "text/plain", "Halaman tidak ditemukan"); });
  server.begin();
}
