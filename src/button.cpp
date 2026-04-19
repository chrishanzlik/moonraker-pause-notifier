#include "button.h"

#include <Arduino.h>

#include "battery.h"
#include "hw_io.h"
#include "pins.h"

bool buttonPressed() {
    return digitalRead(PIN_BUTTON) == LOW;
}

// Vorbedingung: Button bereits als gedrückt erkannt (nach Entprellung).
static ButtonEvent classifyPress() {
    const uint32_t pressStart = millis();
    while (buttonPressed()) {
        if (millis() - pressStart >= BTN_LONG_MS) {
            beepAlarm();  // Long-Press bestätigen
            while (buttonPressed()) { delay(10); }
            return BTN_LONG;
        }
        delay(10);
    }
    const uint32_t releaseTime = millis();
    while (millis() - releaseTime < BTN_DOUBLE_WIN_MS) {
        if (buttonPressed()) {
            delay(BTN_DEBOUNCE_MS);
            if (buttonPressed()) {
                while (buttonPressed()) { delay(10); }
                return BTN_DOUBLE;
            }
        }
        delay(10);
    }
    return BTN_SHORT;
}

ButtonEvent pollButton() {
    if (!buttonPressed()) return BTN_NONE;
    delay(BTN_DEBOUNCE_MS);
    if (!buttonPressed()) return BTN_NONE;
    return classifyPress();
}

bool delayWithButton(uint32_t ms) {
    const uint32_t start = millis();
    while (millis() - start < ms) {
        const ButtonEvent e = pollButton();
        switch (e) {
            case BTN_SHORT:
                Serial.println(F("Short press -> force poll"));
                beepConfirm();
                return true;
            case BTN_DOUBLE:
                Serial.println(F("Double press -> battery level"));
                showBatteryLevel();
                break;
            case BTN_LONG:
                Serial.println(F("Long press -> restart"));
                Serial.flush();
                ESP.restart();
                break;
            default:
                break;
        }
        delay(10);
    }
    return false;
}
