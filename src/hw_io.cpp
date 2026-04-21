#include "hw_io.h"

#include <Arduino.h>
#include "button.h"
#include "pins.h"

void ioInit() {
    pinMode(PIN_LED,    OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);
    pinMode(PIN_VIBRO,  OUTPUT);
    digitalWrite(PIN_LED,    LOW);
    digitalWrite(PIN_BUZZER, LOW);
    digitalWrite(PIN_VIBRO,  LOW);
}

void setLed(bool on) {
    digitalWrite(PIN_LED, on ? HIGH : LOW);
}

void beepAlarm(uint16_t ms) {
    digitalWrite(PIN_BUZZER, HIGH);
    digitalWrite(PIN_VIBRO,  HIGH);
    delay(ms);
    digitalWrite(PIN_BUZZER, LOW);
    delay(VIBRO_DURATION_MS - ms);
    digitalWrite(PIN_VIBRO,  LOW);
}

void beepConfirm() {
    digitalWrite(PIN_BUZZER, HIGH);
    digitalWrite(PIN_VIBRO,  HIGH);
    delay(BEEP_CONFIRM_MS);
    digitalWrite(PIN_BUZZER, LOW);
    digitalWrite(PIN_VIBRO,  LOW);
}

void blinkPatternFor(const BlinkPattern& p, uint32_t totalMs) {
    const uint32_t start = millis();
    while (millis() - start < totalMs) {
        for (uint8_t i = 0; i < p.count; ++i) {
            setLed(true);
            if (delayWithButton(p.onMs)) return;
            setLed(false);
            if (delayWithButton(p.offMs)) return;
        }
        if (p.groupPauseMs > 0) {
            if (delayWithButton(p.groupPauseMs)) return;
        }
    }
}

bool alarmBlinkWait(uint32_t ms) {
    const uint32_t start = millis();
    while (millis() - start < ms) {
        setLed(true);
        if (delayWithButton(200)) return true;
        setLed(false);
        if (delayWithButton(100)) return true;
    }
    setLed(false);
    return false;
}
