# CLAUDE.md

Kontext für zukünftige Claude-Sessions in diesem Repo.

## Projekt

Handheld-Notifier, der per Moonraker-HTTP-API alle 30 s pollt, ob ein Creality
K1C in den Pause-State geht, und dann LED + Buzzer aktiviert. Akku-Betrieb →
Stromverbrauch ist erstes Design-Kriterium.

## Hardware-Target

- **Board:** Wemos D1 mini (ESP8266, ESP-12E/F) bzw. kompatibler Clone wie
  AZDelivery D1 Mini NodeMCU mit ESP-12F. `platformio.ini` setzt
  `board = d1_mini`.
- **Pflicht-Jumper:** GPIO16 ↔ RST für Deep-Sleep-Wake.
- **Pins:** LED GPIO4, Buzzer GPIO5, Button GPIO14 (INPUT_PULLUP),
  Vibro-Motor GPIO12 (optional, parallel zum Buzzer getriggert), A0 für
  Akku-Spannung.
- Pull-Down an LED-Pin empfohlen, weil GPIOs im Deep Sleep tri-state sind.
- **Stromversorgung:** 1S LiPo/Li-Ion → TP4056 (mit DW01-Schutz) → MT3608
  Boost auf 5 V → Wemos 5V-Pin. MT3608 vor Inbetriebnahme auf 5,0 V trimmen.
- **Akku-Messteiler:** externer 100 kΩ zwischen Akku+ und A0. Zusammen mit
  D1-mini-internem 220k/100k-Teiler ergibt 1:4,2 → 4,2 V = 1023 ADC.

## Code-Struktur (Module)

Der Code ist in mehrere kleine Module aufgeteilt (siehe
[src/](src/)):

- `pins.h` — Pin-Konstanten + `POLL_INTERVAL_S`
- `types.h` — `PrinterState`, `ButtonEvent`, `BlinkPattern`
- `hw_io.{h,cpp}` — LED/Buzzer/Vibro-Ansteuerung, `beepAlarm` /
  `beepConfirm`, `blinkPatternFor`, `alarmBlinkWait`, Blink-Pattern-Konstanten
- `battery.{h,cpp}` — ADC-Messung, `showBatteryLevel` (1-4 Blinks),
  `signalLowBattery`, `shutdownCritical`
- `button.{h,cpp}` — `pollButton()` klassifiziert Short/Double/Long,
  `delayWithButton()` dispatcht Events während Wartezeit
- `rtc_mem.{h,cpp}` — `loadRtc` / `saveRtc` / `rtcLastState`, hält `lastState`
  in anonymer Namespace-Variable
- `net.{h,cpp}` — `connectWifi`, `queryMoonraker` mit State-Mapping
- `main.cpp` — `setup`, `loop`, `goDeepSleep`

Dependency-Richtung ungefähr: main → (net, battery, button, hw_io, rtc_mem) →
(types, pins). `button` hängt an `battery` (Double-Press zeigt Akku-Level),
`hw_io` hängt an `button` (`blinkPatternFor` bricht bei Short-Press ab).

## Design-Entscheidungen (die aus dem Code nicht offensichtlich sind)

- **HTTP statt WebSocket:** Moonraker bietet beides, aber WebSocket würde
  Dauerverbindung bedeuten → kein Deep Sleep möglich. HTTP-Polling ist hier
  Feature, nicht Bug.
- **Sleep-Strategie je State:**
  - Idle / Printing / Fehler-frei → `ESP.deepSleep(30s)` (~20 µA)
  - Pause → Light Sleep via `WiFi.setSleepMode(WIFI_LIGHT_SLEEP, 3)` + `delay`
    (~1–2 mA). GPIO4 bleibt dabei getrieben → LED leuchtet durchgehend. Deep
    Sleep würde die LED ausschalten, daher gezielt Light Sleep nur in Pause.
  - Fehler (WiFi/Moonraker/Klipper) → kein Sleep, 5 s Blink-Pattern, dann
    Retry durch erneuten `loop()`-Durchlauf.
- **Button = Multi-Event-Taster** (Short/Double/Long). GPIO14 mit internem
  Pull-Up. Klassifikation blockierend in `classifyPress()` — bis zu 1,5 s
  (Long-Schwelle) bzw. 300 ms (Double-Window) Latenz nach erstem Press.
  - Short: Force-Poll-Bestätigung + vorzeitiger Abbruch von Wartezeiten
  - Double: Akku-Level als Blink-Code (1-4 Blinks, Viertel-Stufen)
  - Long: `ESP.restart()` mit Bestätigungs-Piep beim Erreichen der Schwelle
  Hardware-Reset via RST wäre einfacher, aber der User will GPIO14 für diese
  Multi-Funktion. Konsequenz: Button wirkt nur während Wake-Phase.
- **Vibro-Motor (GPIO12) optional**: Wird immer parallel zum Buzzer
  geschaltet (in `beepAlarm` / `beepConfirm`). Wenn nicht angeschlossen,
  passiert einfach nichts — keine Sonder-Logik nötig.
  - **Beschaltung**: 3 V / 80 mA Motor am 5 V-Rail (MT3608-Ausgang), per
    BC337 NPN low-side geschaltet, 22 Ω 1/4 W Vorwiderstand (dropt auf 3 V),
    1 kΩ an der Basis, 1N4148 Freilaufdiode parallel zum Motor.
  - **Warum nicht direkt vom GPIO?** Motor zieht 80 mA, GPIO kann nur ~12 mA
    → Transistor Pflicht.
  - **Warum Freilaufdiode trotz Transistor?** Schützt den Transistor (nicht
    den GPIO) vor induktiver Spannungsspitze beim Abschalten. V_CEO des
    BC337 ist nur 45 V, die Spitze kann >100 V erreichen.
  - Schaltplan in [README.md](README.md#vibrations-motor-beschaltung).
- **RTC-User-Memory** (`ESP.rtcUserMemory*`) speichert `lastState` zwischen
  Deep-Sleep-Zyklen. Wird für Beep-on-Transition benötigt (nur einmal beeps
  beim Übergang non-paused → paused, nicht jede 30 s).
- **State-Mapping:** Moonraker `print_stats.state` →
  - `paused` → `STATE_PAUSED` (LED an, Beep, Light Sleep)
  - `complete` → `STATE_COMPLETE` (wie Pause, eigener State wegen log/debug)
  - `printing` → `STATE_PRINTING` (Deep Sleep)
  - `error` → `STATE_ERROR` (3 Beeps, aggressives Flackern, Light Sleep)
  - `standby` / `cancelled` → `STATE_IDLE` (Deep Sleep)
  - Feld fehlt → `STATE_UNKNOWN` → Fehler-Blink-Retry.
  `STATE_PAUSED` und `STATE_COMPLETE` werden gleich behandelt (User-Wunsch),
  aber als separate enum-Werte erhalten bleiben für künftige Differenzierung
  und RTC-Transition-Detection.
- **Akku-Monitoring:** Messung zu Beginn jeder `loop()`-Iteration vor dem
  WiFi-Connect (ADC ist ohne aktives RF stabiler). Schwellen 3,5 V (low) und
  3,2 V (critical). Bei Critical: `ESP.deepSleep(0)` → wacht nur mit RST
  wieder auf (auch nicht durch Ladevorgang). Low-Warnung wird jeden Wake neu
  ausgegeben, keine Hysterese nötig. Unter 2,5 V = "kein Akku angeschlossen",
  um Fehlauslösung bei USB-Only-Betrieb zu vermeiden.
- **ADC-Kalibrierung:** `BATTERY_FULL_V` in main.cpp ist der Punkt zum
  Feintunen, falls Multimeter-Messung abweicht. ESP8266-interner ADC-Ref
  ist nicht exakt 1,0 V → ~1–3 % Abweichung zu erwarten.

## Config

- `include/config.h` ist **gitignored** (enthält WLAN-Passwort).
- Template: `include/config.h.example`.
- Pflicht-Defines: `WIFI_SSID`, `WIFI_PASSWORD`, `MOONRAKER_HOST`,
  `MOONRAKER_PORT` (Standard 7125).

## Build

```bash
pio run              # build
pio run -t upload    # flash
pio device monitor   # 115200 baud
```

## Sprache

User schreibt und erwartet Antworten auf **Deutsch**.

## Handhabungs-Reminder (bitte aktiv ansprechen)

Diese Punkte sind **leicht zu vergessen und haben echte Konsequenzen**. Bei
relevanten Themen den User proaktiv erinnern:

- Wenn User über **Inbetriebnahme / ersten Aufbau** spricht:
  → MT3608 **vor** Anschluss ans D1 mini per Multimeter auf genau 5,0 V
    trimmen. Höher = Hardware-Schaden.
  → TP4056 muss die Variante mit Schutz sein (4 Pads, DW01+FS8205A).
  → GPIO16 ↔ RST muss gebrückt sein, sonst kein Aufwachen.
- Wenn User **Akku-Spannungswerte im Serial-Log** zeigt oder über
  Akku-Messung spricht:
  → Einmalig mit Multimeter kalibrieren und ggf. `BATTERY_FULL_V` in
    [src/main.cpp](src/main.cpp) anpassen.
- Wenn User sagt "das Gerät geht nicht mehr an" oder ähnlich nach Akku-
  Entladung:
  → Nach Critical-Shutdown (`ESP.deepSleep(0)`) weckt der ESP **nicht**
    selbst beim Laden. User muss RST-Taster am D1 mini drücken.
- Wenn User den **GPIO14-Taster** testet und "der macht nichts" sagt:
  → Wirkt nur während Wake-Phase. Im Deep Sleep ist der Taster inaktiv.
    Für Hard-Reset aus Deep Sleep wäre RST am D1 mini nötig.

Siehe auch die Inbetriebnahme-Checkliste in [README.md](README.md).
