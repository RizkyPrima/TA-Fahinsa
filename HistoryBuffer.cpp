#include "HistoryBuffer.h"

LogEntry* historyBuf = nullptr;
int  historyCapacity = 0;
int  historyHead = 0;
int  historyCount = 0;
bool usingPSRAM = false;

static const int HISTORY_CAPACITY_PSRAM = 5000;
static const int HISTORY_CAPACITY_HEAP  = 300;

void setupPSRAMBuffer() {
  if (psramFound()) {
    historyCapacity = HISTORY_CAPACITY_PSRAM;
    historyBuf = (LogEntry*) ps_malloc(sizeof(LogEntry) * historyCapacity);
    usingPSRAM = (historyBuf != nullptr);
  }
  if (!usingPSRAM) {
    historyCapacity = HISTORY_CAPACITY_HEAP;
    historyBuf = (LogEntry*) malloc(sizeof(LogEntry) * historyCapacity);
  }
  Serial.printf("Buffer histori: %d entry (%s), %.1f KB\n", historyCapacity,
                usingPSRAM ? "PSRAM" : "heap internal (fallback)",
                (sizeof(LogEntry) * historyCapacity) / 1024.0);
}

void logToHistory(uint32_t t_ms, float V, float I, float S, float E, float fuzzy,
                   uint8_t status, bool relay, bool leak) {
  if (historyBuf == nullptr) return;
  LogEntry &e = historyBuf[historyHead];
  e.t_ms = t_ms; e.V = V; e.I = I; e.S = S; e.E = E; e.fuzzy = fuzzy;
  e.status = status; e.relay = relay ? 1 : 0; e.leak = leak ? 1 : 0;
  historyHead = (historyHead + 1) % historyCapacity;
  if (historyCount < historyCapacity) historyCount++;
}

int historyChronoIndex(int i) {
  int start = (historyCount < historyCapacity) ? 0 : historyHead;
  return (start + i) % historyCapacity;
}
