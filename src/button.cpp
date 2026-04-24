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
            beepConfirm();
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
                const uint32_t release2 = millis();
                while (millis() - release2 < BTN_DOUBLE_WIN_MS) {
                    if (buttonPressed()) {
                        delay(BTN_DEBOUNCE_MS);
                        if (buttonPressed()) {
                            while (buttonPressed()) { delay(10); }
                            return BTN_TRIPLE;
                        }
                    }
                    delay(10);
                }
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

ButtonEvent delayWithButton(uint32_t ms) {
    const uint32_t start = millis();
    while (millis() - start < ms) {
        const ButtonEvent e = pollButton();
        switch (e) {
            case BTN_SHORT:
                Serial.println(F("Short press -> force poll"));
                beepConfirm();
                return BTN_SHORT;
            case BTN_DOUBLE: {
                Serial.println(F("Double press -> battery level"));
                const bool ledWasOn = digitalRead(PIN_LED);
                showBatteryLevel();
                setLed(ledWasOn);
                break;
            }
            case BTN_TRIPLE:
                return BTN_TRIPLE;
            case BTN_LONG:
                return BTN_LONG;
            default:
                break;
        }
        delay(10);
    }
    return BTN_NONE;
}
