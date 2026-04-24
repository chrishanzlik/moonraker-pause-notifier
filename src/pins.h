#pragma once

#include <stdint.h>

// Pinbelegung. Für Deep Sleep muss GPIO16 fest mit RST verbunden sein.
constexpr uint8_t PIN_LED    = 4;    // D2
constexpr uint8_t PIN_BUZZER = 14;   // D5
constexpr uint8_t PIN_BUTTON = 5;    // D1
constexpr uint8_t PIN_VIBRO  = 12;   // D6 - optional, parallel zum Buzzer
// Akku-Messung: A0 (D1 mini) mit externem 100 kΩ in Reihe.

// Zentrales Poll-Intervall (Deep Sleep Idle, Light Sleep Pause/Complete/Error)
constexpr uint32_t POLL_INTERVAL_S = 30;
