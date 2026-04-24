#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <Ticker.h>

#include "battery.h"
#include "config.h"
#include "button.h"
#include "hw_io.h"
#include "net.h"
#include "pins.h"
#include "rtc_mem.h"
#include "types.h"

constexpr uint32_t ERROR_BLINK_MS = 5000;  // Blinkdauer bevor Retry

static Ticker gcodeBlinkTicker;
static void gcodeBlinkToggle() { digitalWrite(PIN_LED, !digitalRead(PIN_LED)); }

static bool sendGcodeWithBlink(const char* script, uint32_t timeoutMs = 120000) {
    gcodeBlinkTicker.attach_ms(100, gcodeBlinkToggle);
    const bool ok = sendGcode(script, timeoutMs);
    gcodeBlinkTicker.detach();
    setLed(true);
    return ok;
}

static void goDeepSleep() {
    setLed(false);
    digitalWrite(PIN_BUZZER, LOW);
    digitalWrite(PIN_VIBRO,  LOW);
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    Serial.print(F("Deep sleep for "));
    Serial.print(POLL_INTERVAL_S);
    Serial.println(F("s"));
    Serial.flush();
    ESP.deepSleep(static_cast<uint64_t>(POLL_INTERVAL_S) * 1000000ULL);
}

void setup() {
    ioInit();
    pinMode(PIN_BUTTON, INPUT_PULLUP);

    Serial.begin(115200);
    delay(50);
    Serial.println();
    Serial.println(F("moonraker-pause-notifier boot"));

    if (loadRtc()) {
        Serial.printf("RTC: lastState=%u\n", rtcLastState());
    } else {
        Serial.println(F("RTC: cold start"));
    }

    if (ESP.getResetInfoPtr()->reason == REASON_DEFAULT_RST) {
        showBatteryLevel();
    }
}

void loop() {
    // Button-Event früh behandeln (User kann direkt nach Wake drücken)
    const ButtonEvent be = pollButton();
    switch (be) {
        case BTN_SHORT:  beepConfirm();      break;  // wir pollen eh gleich
        case BTN_DOUBLE: showBatteryLevel(); break;
        default: break;
    }

    // Akku messen vor WiFi (ADC sauberer ohne aktiven RF-Betrieb)
    const float vbat = readBatteryVoltage();
    Serial.printf("Battery: %.2f V\n", vbat);

    if (vbat >= BATTERY_MIN_VALID_V && vbat < BATTERY_CRIT_V) {
        shutdownCritical();  // kehrt nie zurück
    }
    if (vbat >= BATTERY_MIN_VALID_V && vbat < BATTERY_LOW_V) {
        Serial.println(F("-> Battery low, warn"));
        signalLowBattery();
    }

    if (!connectWifi()) {
        Serial.println(F("-> WiFi error, blink & retry"));
        blinkPatternFor(BLINK_WIFI, ERROR_BLINK_MS);
        return;
    }

    PrinterState current;
    if (!queryMoonraker(current)) {
        if (WiFi.status() != WL_CONNECTED) {
            Serial.println(F("-> WiFi dropped during query"));
            blinkPatternFor(BLINK_WIFI, ERROR_BLINK_MS);
        } else {
            Serial.println(F("-> Moonraker error"));
            blinkPatternFor(BLINK_MOONRAKER, ERROR_BLINK_MS);
        }
        return;
    }

    if (current == STATE_UNKNOWN) {
        Serial.println(F("-> Printer/Klipper not ready"));
        blinkPatternFor(BLINK_PRINTER, ERROR_BLINK_MS);
        return;
    }

    const uint8_t last = rtcLastState();
    saveRtc(current);

    // ERROR: eigener Alarm (3 Pieps + aggressives Blink-Muster, Light Sleep)
    if (current == STATE_ERROR) {
        if (last != STATE_ERROR) {
            Serial.println(F("-> PRINTER ERROR: alarm"));
            for (uint8_t i = 0; i < 3; ++i) {
                beepAlarm();
                delay(150);
            }
        }
        WiFi.setSleepMode(WIFI_LIGHT_SLEEP, 3);
        alarmBlinkWait(POLL_INTERVAL_S * 1000UL);
        return;
    }

    // PAUSED oder COMPLETE: LED an, Übergangs-Piep, Light Sleep
    static bool filamentEjected = false;
    if (current == STATE_PAUSED || current == STATE_COMPLETE) {
        if (last != current) {
            Serial.printf("-> %s entered: beep\n",
                          current == STATE_PAUSED ? "PAUSE" : "COMPLETE");
            beepAlarm();
            filamentEjected = false;
        }
        setLed(true);
        // Light Sleep: GPIO bleibt getrieben, LED leuchtet durchgehend.
        WiFi.setSleepMode(WIFI_LIGHT_SLEEP, 3);
        const ButtonEvent waitResult = delayWithButton(POLL_INTERVAL_S * 1000UL);
        if (current == STATE_PAUSED && waitResult == BTN_LONG) {
            if (!filamentEjected) {
                Serial.println(F("Long press -> filament unload"));
                if (sendGcodeWithBlink(FILAMENT_CHANGE_MACRO)) {
                    filamentEjected = true;
                    for (uint8_t i = 0; i < 4; ++i) {
                        digitalWrite(PIN_BUZZER, HIGH);
                        delay(80);
                        digitalWrite(PIN_BUZZER, LOW);
                        delay(80);
                    }
                } else {
                    beepAlarm(300);
                }
            } else {
                Serial.println(F("Long press -> resume after filament change"));
                if (sendGcodeWithBlink(SWAP_RESUME_MACRO)) {
                    filamentEjected = false;
                    beepConfirm();
                } else {
                    beepAlarm(300);
                }
            }
        }
        return;
    }

    // STATE_IDLE oder STATE_PRINTING: LED aus, Deep Sleep
    setLed(false);
    goDeepSleep();
}
