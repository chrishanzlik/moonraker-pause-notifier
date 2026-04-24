#include "battery.h"

#include <Arduino.h>
#include <ESP8266WiFi.h>

#include "hw_io.h"
#include "pins.h"

float readBatteryVoltage() {
    uint32_t sum = 0;
    for (uint8_t i = 0; i < BATTERY_SAMPLES; ++i) {
        sum += analogRead(A0);
        delay(2);
    }
    return (sum / static_cast<float>(BATTERY_SAMPLES)) * BATTERY_CAL_FACTOR;
}

void showBatteryLevel() {
    const float vbat = readBatteryVoltage();
    Serial.printf("Battery level query: %.2f V\n", vbat);

    if (vbat < BATTERY_MIN_VALID_V) {
        // "kein Akku" – 3 kurze Pieps statt Blinks
        for (uint8_t i = 0; i < 3; ++i) {
            digitalWrite(PIN_BUZZER, HIGH);
            delay(50);
            digitalWrite(PIN_BUZZER, LOW);
            delay(80);
        }
        return;
    }

    uint8_t blinks;
    if      (vbat >= BATTERY_LVL4_V) blinks = 4;
    else if (vbat >= BATTERY_LVL3_V) blinks = 3;
    else if (vbat >= BATTERY_LVL2_V) blinks = 2;
    else                              blinks = 1;

    setLed(false);
    delay(1000);
    for (uint8_t i = 0; i < blinks; ++i) {
        setLed(true);
        delay(250);
        setLed(false);
        delay(250);
    }
    delay(1000);
}

void signalLowBattery() {
    for (uint8_t i = 0; i < 2; ++i) {
        digitalWrite(PIN_BUZZER, HIGH);
        delay(80);
        digitalWrite(PIN_BUZZER, LOW);
        delay(120);
    }
    for (uint8_t i = 0; i < 4; ++i) {
        setLed(true);
        delay(80);
        setLed(false);
        delay(80);
    }
}

void shutdownCritical() {
    Serial.println(F("-> BATTERY CRITICAL, shutting down"));
    Serial.flush();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    digitalWrite(PIN_BUZZER, HIGH);
    delay(500);
    digitalWrite(PIN_BUZZER, LOW);
    for (uint8_t i = 0; i < 5; ++i) {
        setLed(true);
        delay(400);
        setLed(false);
        delay(400);
    }
    ESP.deepSleep(0);  // Dauer-Schlaf, Wake nur per RST
    while (true) {}
}
