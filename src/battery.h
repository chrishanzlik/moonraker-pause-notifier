#pragma once

#include <stdint.h>

// Externer 100 kΩ in Serie zum A0, D1-mini-interner Teiler 220k/100k.
// V_bat = adc * 4.2 V / 1023. Bei Abweichung zum Multimeter BATTERY_FULL_V
// kalibrieren.
constexpr float BATTERY_FULL_V      = 4.04f;
constexpr float BATTERY_CAL_FACTOR  = BATTERY_FULL_V / 1023.0f;
constexpr float BATTERY_LOW_V       = 3.5f;   // Warnung
constexpr float BATTERY_CRIT_V      = 3.2f;   // Dauer-Deep-Sleep
constexpr float BATTERY_MIN_VALID_V = 2.5f;   // darunter: kein Akku erkannt

// Akku-Level-Anzeige (Doppelklick): Blink-Anzahl nach Spannung.
constexpr float BATTERY_LVL4_V = 3.90f;   // >= 4 Blinks
constexpr float BATTERY_LVL3_V = 3.70f;   // >= 3 Blinks
constexpr float BATTERY_LVL2_V = 3.50f;   // >= 2 Blinks
// darunter: 1 Blink

constexpr uint8_t BATTERY_SAMPLES = 8;

float readBatteryVoltage();
void showBatteryLevel();
void signalLowBattery();
[[noreturn]] void shutdownCritical();
