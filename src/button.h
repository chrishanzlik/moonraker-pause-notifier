#pragma once

#include <stdint.h>
#include "types.h"

constexpr uint16_t BTN_DEBOUNCE_MS   = 30;
constexpr uint16_t BTN_LONG_MS       = 5000;
constexpr uint16_t BTN_DOUBLE_WIN_MS = 300;

bool buttonPressed();

// Nicht-blockierend: bei ungedrücktem Button sofortiges BTN_NONE.
// Bei Press wird klassifiziert (blockiert bis Klassifikation fest).
ButtonEvent pollButton();

// Wartet ms Millisekunden mit Button-Dispatch.
// Returns BTN_SHORT (Abbruch durch User), BTN_TRIPLE (Filament-Wechsel),
// oder BTN_NONE (Timeout). Double/Long werden intern behandelt.
ButtonEvent delayWithButton(uint32_t ms);
