#pragma once

#include <stdint.h>
#include "types.h"

constexpr uint32_t WIFI_TIMEOUT_MS = 15000;
constexpr uint32_t HTTP_TIMEOUT_MS = 5000;

// Stellt WLAN-Verbindung her. Returns false bei Timeout.
bool connectWifi();

// Fragt Moonraker ab und setzt outState.
// Returns false bei HTTP-/Netzwerk-Fehler; bei fehlendem State-Feld wird
// outState = STATE_UNKNOWN gesetzt und true zurückgegeben.
bool queryMoonraker(PrinterState& outState);

// Sendet G-Code-Script an Moonraker. Returns true bei HTTP 200.
// timeoutMs grosszügig wählen — Endpoint blockiert bis Macro fertig ist.
bool sendGcode(const char* script, uint32_t timeoutMs = 300000);
