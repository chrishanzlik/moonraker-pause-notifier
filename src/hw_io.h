#pragma once

#include <stdint.h>
#include "types.h"

constexpr uint16_t BEEP_DURATION_MS  = 150;
constexpr uint16_t VIBRO_DURATION_MS = 1000;
constexpr uint16_t BEEP_CONFIRM_MS  = 80;

// Blink-Codes für Fehler-Retries
constexpr BlinkPattern BLINK_WIFI      = {  80,  80, 1,   0 };
constexpr BlinkPattern BLINK_MOONRAKER = { 150, 150, 2, 600 };
constexpr BlinkPattern BLINK_PRINTER   = { 150, 150, 3, 600 };

void ioInit();
void setLed(bool on);

// Piep + Vibro: Alarm (Pause/Complete/Error-Übergang, Long-Press)
void beepAlarm(uint16_t ms = BEEP_DURATION_MS);

// Piep + Vibro: kurzer Bestätigungs-Ton
void beepConfirm();

// Blinkt Muster bis totalMs abgelaufen oder durch Short-Press abgebrochen.
void blinkPatternFor(const BlinkPattern& p, uint32_t totalMs);

// Aggressives Alarm-Blinken (STATE_ERROR). Returns true bei Short-Press.
bool alarmBlinkWait(uint32_t ms);
