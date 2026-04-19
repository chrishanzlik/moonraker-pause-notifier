#pragma once

#include <stdint.h>

// RTC-User-Memory: übersteht Deep Sleep, nicht aber Power-Off oder ESP.restart().
// Wir speichern nur den letzten Drucker-State, um Beep-on-Transition zu erkennen.

bool loadRtc();                  // true wenn gültige Daten gelesen wurden
void saveRtc(uint8_t state);
uint8_t rtcLastState();          // liefert den zuletzt geladenen/gespeicherten Wert
