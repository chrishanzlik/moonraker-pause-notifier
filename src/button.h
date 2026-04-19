#pragma once

#include <stdint.h>
#include "types.h"

constexpr uint16_t BTN_DEBOUNCE_MS   = 30;
constexpr uint16_t BTN_LONG_MS       = 1500;
constexpr uint16_t BTN_DOUBLE_WIN_MS = 300;

bool buttonPressed();

// Nicht-blockierend: bei ungedrücktem Button sofortiges BTN_NONE.
// Bei Press wird klassifiziert (blockiert bis Klassifikation fest).
ButtonEvent pollButton();

// Wartet ms Millisekunden mit Button-Dispatch:
//  - Short-Press: Bestätigungs-Piep, vorzeitiger Abbruch (returns true)
//  - Double-Press: Akku-Level-Anzeige, weiter warten
//  - Long-Press: ESP.restart() (kehrt nie zurück)
bool delayWithButton(uint32_t ms);
