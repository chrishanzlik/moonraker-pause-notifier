#pragma once

#include <stdint.h>

enum PrinterState : uint8_t {
    STATE_UNKNOWN  = 0,   // Klipper-Feld fehlt
    STATE_IDLE     = 1,   // standby, cancelled
    STATE_PRINTING = 2,
    STATE_PAUSED   = 3,
    STATE_COMPLETE = 4,   // wie Pause behandelt (Benachrichtigung)
    STATE_ERROR    = 5,   // Klipper meldet "error", eigener Alarm
};

enum ButtonEvent : uint8_t {
    BTN_NONE   = 0,
    BTN_SHORT  = 1,
    BTN_DOUBLE = 2,
    BTN_LONG   = 3,
    BTN_TRIPLE = 4,
};

struct BlinkPattern {
    uint16_t onMs;
    uint16_t offMs;
    uint8_t  count;
    uint16_t groupPauseMs;
};
