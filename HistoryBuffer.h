#pragma once
#include <Arduino.h>

struct LogEntry {
  uint32_t t_ms;
  float V, I, S, E, fuzzy;
  uint8_t status;
  uint8_t relay;
  uint8_t leak;
};

extern LogEntry* historyBuf;
extern int  historyCapacity;
extern int  historyHead;
extern int  historyCount;
extern bool usingPSRAM;

void setupPSRAMBuffer();

void logToHistory(uint32_t t_ms, float V, float I, float S, float E, float fuzzy,
                   uint8_t status, bool relay, bool leak);

int historyChronoIndex(int i);
