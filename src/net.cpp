#include "net.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <string.h>

#include "battery.h"
#include "button.h"
#include "config.h"

bool connectWifi() {
    if (WiFi.status() == WL_CONNECTED) return true;

    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print(F("WiFi connecting"));
    const uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > WIFI_TIMEOUT_MS) {
            Serial.println(F(" timeout"));
            return false;
        }
        const ButtonEvent e = pollButton();
        if (e == BTN_DOUBLE) showBatteryLevel();
        // BTN_SHORT: wir versuchen eh gleich erneut – ignoriert.
        delay(200);
        Serial.print('.');
    }
    Serial.print(F(" OK, IP="));
    Serial.println(WiFi.localIP());
    return true;
}

bool queryMoonraker(PrinterState& outState) {
    WiFiClient client;
    HTTPClient http;
    http.setTimeout(HTTP_TIMEOUT_MS);

    String url = String(F("http://")) + MOONRAKER_HOST + ':' + MOONRAKER_PORT +
                 F("/printer/objects/query?print_stats=state");

    if (!http.begin(client, url)) {
        Serial.println(F("HTTP begin failed"));
        return false;
    }

    const int code = http.GET();
    if (code != 200) {
        Serial.printf("HTTP GET failed: %d\n", code);
        http.end();
        return false;
    }

    JsonDocument doc;
    const DeserializationError err = deserializeJson(doc, http.getStream());
    http.end();

    if (err) {
        Serial.print(F("JSON parse error: "));
        Serial.println(err.c_str());
        return false;
    }

    const char* state = doc["result"]["status"]["print_stats"]["state"];
    if (!state) {
        Serial.println(F("state field missing"));
        outState = STATE_UNKNOWN;
        return true;
    }

    Serial.print(F("Printer state: "));
    Serial.println(state);

    if      (strcmp(state, "paused")   == 0) outState = STATE_PAUSED;
    else if (strcmp(state, "complete") == 0) outState = STATE_COMPLETE;
    else if (strcmp(state, "printing") == 0) outState = STATE_PRINTING;
    else if (strcmp(state, "error")    == 0) outState = STATE_ERROR;
    else                                     outState = STATE_IDLE;  // standby, cancelled
    return true;
}

bool sendGcode(const char* script, uint32_t timeoutMs) {
    WiFiClient client;
    if (!client.connect(MOONRAKER_HOST, MOONRAKER_PORT)) {
        Serial.println(F("sendGcode: connect failed"));
        return false;
    }

    JsonDocument doc;
    doc["script"] = script;
    String body;
    serializeJson(doc, body);

    client.print(F("POST /printer/gcode/script HTTP/1.1\r\n"));
    client.print(String(F("Host: ")) + MOONRAKER_HOST + ':' + MOONRAKER_PORT + F("\r\n"));
    client.print(F("Content-Type: application/json\r\n"));
    client.print(F("Content-Length: "));
    client.print(body.length());
    client.print(F("\r\nConnection: close\r\n\r\n"));
    client.print(body);
    client.flush();

    const uint32_t deadline = millis() + timeoutMs;
    while (!client.available()) {
        if (!client.connected()) {
            Serial.println(F("sendGcode: connection lost"));
            client.stop();
            return false;
        }
        if (millis() > deadline) {
            Serial.println(F("sendGcode: timeout"));
            client.stop();
            return false;
        }
        delay(10);
    }

    String statusLine = client.readStringUntil('\n');
    client.stop();

    Serial.printf("sendGcode '%s' -> %s\n", script, statusLine.c_str());
    return statusLine.indexOf(F(" 200 ")) > 0;
}
