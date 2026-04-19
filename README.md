# moonraker-pause-notifier

Handheld, akkubetriebener Notifier auf ESP8266-Basis, der die Moonraker-HTTP-API
eines Creality K1C alle 30 s abfragt und per LED + Buzzer meldet, wenn der
Drucker in den Pause-State wechselt.

## Hardware

### Stückliste

| Teil              | Empfehlung                                                          |
|-------------------|---------------------------------------------------------------------|
| MCU               | Wemos D1 mini (z. B. AZDelivery D1 Mini NodeMCU, ESP-12F)           |
| LED               | 1x LED beliebiger Farbe + Vorwiderstand (z. B. 330 Ω)               |
| Buzzer            | Aktiv-Buzzer, 3,3 V, möglichst kleine Stromaufnahme                 |
| Taster            | Kurzhub-Taster, Low-Side gegen GND                                  |
| Vibro (optional)  | 3 V Vibrations-Motor (≤80 mA) + NPN BC337 + 1 kΩ Basis-Widerstand + 22 Ω 1/4 W Vorwiderstand + 1N4148 Freilaufdiode |
| Pull-Down LED     | 10 kΩ (empfohlen, siehe unten)                                      |
| Brücke GPIO16→RST | Drahtbrücke oder 470 Ω als Schutzwiderstand                         |
| Akku              | 1S Li-Ion oder LiPo (18650, 14500 oder Flachzelle mit Stecker)      |
| Laderegler        | **TP4056 mit Schutz** (DW01+FS8205A, Board mit 4 Pads `B± / OUT±`)  |
| Step-Up           | MT3608 (Boost 3,7 V → 5 V, einstellbar, min. ~500 mA)               |
| Messwiderstand    | 100 kΩ für Spannungsteiler am A0                                    |

### Pinbelegung

| Funktion         | GPIO   | Pin am D1 mini | Verdrahtung                                |
|------------------|--------|----------------|--------------------------------------------|
| LED              | GPIO4  | D2             | GPIO → Vorwiderstand → LED → GND           |
| Buzzer (aktiv)   | GPIO5  | D1             | GPIO → Buzzer+, Buzzer− → GND              |
| Taster (Multi)   | GPIO14 | D5             | GPIO ↔ Taster ↔ GND (interner Pull-Up)     |
| Vibro-Motor (opt)| GPIO12 | D6             | GPIO → Basis NPN; siehe [Vibro-Beschaltung](#vibrations-motor-beschaltung) |
| Wake-Up          | GPIO16 | D0             | **Muss mit RST verbunden sein**            |
| Akku-Messung     | A0     | A0             | Akku+ → 100 kΩ → A0 (siehe Abschnitt Akku) |

### Wichtige Hinweise

- **GPIO16 ↔ RST ist Pflicht** für Deep Sleep. Ohne diese Verbindung wacht der
  ESP8266 nie wieder auf. Ein 470 Ω Widerstand in Reihe ist üblich, damit der
  Reset-Taster auf der Platine weiterhin funktioniert.
- **Pull-Down an GPIO4 (LED)** mit 10 kΩ nach GND empfohlen. Während Deep
  Sleep sind GPIOs hochohmig – ohne Pull-Down kann die LED schwach glimmen.
- **Buzzer-Strom**: ESP8266-GPIOs liefern komfortabel ~12 mA. Aktiv-Buzzer mit
  höherer Stromaufnahme (>15 mA) über einen NPN-Transistor + Basiswiderstand
  ansteuern.
- **Taster-Reset** ist ein Software-Reset (`ESP.restart()`) und funktioniert
  nur, solange der ESP wach ist (Wake-Phase alle 30 s oder Fehler-/Pause-
  State). Für einen Hardware-Reset während Deep Sleep müsste der Taster
  zusätzlich an RST liegen – dann wäre GPIO14 aber nicht frei für andere
  Funktionen.
- **Akku-Anschluss** siehe Abschnitt [Stromversorgung & Akku-Monitoring](#stromversorgung--akku-monitoring).

### Vibrations-Motor-Beschaltung

Der 3 V / ≤80 mA Vibro-Motor wird vom **5 V-Rail** (MT3608-Ausgang) gespeist
und per **NPN-Low-Side-Switch** von GPIO12 geschaltet. Ein Vorwiderstand
bringt die Spannung am Motor auf ~3 V; eine Freilaufdiode schützt den
Transistor vor der induktiven Spannungsspitze beim Abschalten.

```
        +5V (MT3608)
           │
         [22 Ω, 1/4 W]     ← droppt 5 V → ~3 V @ 80 mA
           │
           ├──────────┐
           │          │
          [M]       [1N4148]   Freilaufdiode, Kathode nach +
           │          │        (parallel zum Motor)
           ├──────────┘
           │
        Kollektor
           │
           C
          BC337 (NPN, Low-Side Switch)
           B ──[1 kΩ]── GPIO12 (D6)
           E
           │
          GND
```

**Rechenweg Widerstand:**
`R = (5 V − 3 V_Motor − 0,2 V V_CE(sat)) / 0,08 A ≈ 22 Ω`, Verlustleistung
`P = 1,8 V × 80 mA ≈ 144 mW` → 1/4 W reicht locker. 1/8 W würde
grenzwertig (>100 % Last, wird sehr warm beim Anlaufstrom).

**Warum beides?** Transistor ist nötig weil GPIO nur ~12 mA liefert (Motor
will 80 mA, das 7-fache). Freilaufdiode ist auch *mit* Transistor Pflicht:
ohne sie kann die Spannungsspitze beim Ausschalten 100+ V erreichen und
den Transistor zerstören.

**Alternative ohne Vorwiderstand:** Motor am 3V3-Rail des D1 mini
(~3,3 V ≈ 3 V-Motor tolerabel, 10 % Überspannung bei kurzen Impulsen
unkritisch). Dann entfällt der 22-Ω-Widerstand, Transistor und Diode
bleiben Pflicht.

## Stromversorgung & Akku-Monitoring

### Versorgungs-Kette

```
  +-------+      +----------+      +---------+      +-----------+
  | Zelle | ---> | TP4056   | ---> | MT3608  | ---> | D1 mini   |
  | 1S Li | <--- | m. Schutz|      | Boost   |      | 5V-Pin    |
  +-------+      | (USB-C)  |      | auf 5 V |      +-----------+
                 +----------+      +---------+
```

- **TP4056 mit Schutz**: Das Board mit den 4 Lötpads `B+ B- OUT+ OUT-` (DW01 +
  FS8205A). Die Version *ohne* Schutz (nur `BAT+ BAT-`) führt unweigerlich
  zur Tiefentladung der Zelle.
- **MT3608** wird *einmalig* mit Multimeter auf exakt **5,0 V** Ausgang
  eingestellt (Trim-Poti drehen). Höhere Ausgangsspannungen können den
  Wemos-Regler belasten oder den ESP beschädigen.
- **D1 mini 5V-Pin** nimmt die 5 V entgegen, der interne Regler macht daraus
  saubere 3,3 V für den ESP.

### Akku-Spannungs-Messung

Der ESP8266 hat nur einen ADC (0–1,0 V), der D1 mini hat einen Teiler
220 k : 100 k am A0 (bringt 0–3,2 V). Für einen 4,2 V Akku kommt ein
**externer 100 kΩ Widerstand in Serie**:

```
  TP4056 OUT+ (oder MT3608 VIN) ---[100 kΩ]---+--- A0 (D1 mini)
                                              |
  (intern: 220 kΩ --- ADC --- 100 kΩ --- GND)
```

Das ergibt Gesamtverhältnis **1 : 4,2** → 4,2 V am Akku = 1,0 V am internen
ADC = Rohwert ~1023. Der Code rechnet mit `V_bat = adc * 4.2 / 1023`.

Ruhestrom durch den Teiler: ~10 µA. Falls wichtig: 330 kΩ statt 100 kΩ →
~3 µA, Auflösung ist bei unseren Schwellen immer noch genug.

### Kalibrierung

ADC-Referenz und Widerstands-Toleranz führen leicht zu 1–3 % Abweichung.
Einfache Korrektur: Akku-Spannung einmal per Multimeter messen, gegen
Serial-Ausgabe vergleichen, Konstante `BATTERY_FULL_V` in
[src/main.cpp](src/main.cpp) entsprechend anpassen (z. B. auf 4,05 wenn der
ESP 4,20 meldet obwohl 3,95 V real anliegen).

### Schwellen

| Zellspannung       | Verhalten                                          |
|--------------------|----------------------------------------------------|
| > 3,5 V            | normal                                             |
| 3,2 – 3,5 V        | **Low**: 2 Pieps + 4 schnelle Blinks pro Wake, normales Polling |
| < 3,2 V            | **Critical**: 1 langer Piep + 5 langsame Blinks, dann Dauer-Deep-Sleep bis manuellem RST |
| < 2,5 V (oder ohne Akku) | Erkennung "kein Akku" → keine Warnung, normales Verhalten |

Nach Tiefentladungs-Abschaltung weckt der ESP sich nicht von selbst, auch
nicht beim Einstecken des Ladekabels. Nach dem Laden einmal kurz den
RST-Taster (auf dem D1 mini) drücken.

## Verhalten

### States

| Drucker-Status              | LED                              | Buzzer + Vibro        | CPU                |
|-----------------------------|----------------------------------|-----------------------|--------------------|
| Idle / Standby              | aus                              | –                     | Deep Sleep 30 s    |
| Druckt                      | aus                              | –                     | Deep Sleep 30 s    |
| **Pause**                   | **dauerhaft an**                 | 1× Alarm-Piep beim Übergang | Light Sleep 30 s   |
| **Fertig (complete)**       | **dauerhaft an**                 | 1× Alarm-Piep beim Übergang | Light Sleep 30 s   |
| **Drucker-Error**           | schnelles Flackern (200/100 ms)  | 3× Alarm-Piep beim Übergang | Light Sleep 30 s   |
| Fehler: kein WLAN           | sehr schnell (1× / 160 ms)       | –                     | wach, Retry nach 5 s |
| Fehler: Moonraker offline   | 2× 150 ms + 600 ms Pause         | –                     | wach, Retry nach 5 s |
| Fehler: Klipper not ready   | 3× 150 ms + 600 ms Pause         | –                     | wach, Retry nach 5 s |
| Akku niedrig (<3,5 V)       | 4× schnell (80/80 ms) zu Beginn jedes Wake | 2× kurz (80 ms) | wie Druckerstate   |
| Akku kritisch (<3,2 V)      | 5× langsam (400/400 ms) einmalig | 1× lang (500 ms)      | Dauer-Deep-Sleep   |

### Taster-Funktionen (GPIO14)

| Aktion            | Dauer          | Reaktion                                              |
|-------------------|----------------|-------------------------------------------------------|
| **Kurz drücken**  | < 300 ms       | Force-Poll: Sofortige Prüfung, kurzer Bestätigungs-Piep, zurück in Sleep |
| **Doppelt drücken** | 2× in < 300 ms | Akku-Anzeige per LED-Blinks (1–4, je Viertel-Stufe)   |
| **Lang drücken**  | ≥ 1500 ms      | Software-Reset (`ESP.restart()`) mit langem Bestätigungs-Piep |

Hinweis: Der Taster wirkt nur während der Wach-Phase. Im Deep Sleep ist er
inaktiv; für Hard-Reset aus Deep Sleep den RST-Taster auf dem D1 mini nutzen.

### Stromverbrauch (grob)

| Phase                 | Strom am ESP8266   |
|-----------------------|--------------------|
| Deep Sleep            | ~20 µA             |
| Light Sleep (Pause)   | ~1–2 mA            |
| Wake / WiFi aktiv     | ~70–80 mA (kurz)   |

Bei 30 s Zyklus und einer Wachphase von ~3 s liegt der Durchschnitt im
Idle/Printing-Modus typisch bei <10 mA – ein 1000 mAh Akku reicht damit
mehrere Wochen. Im Pause-State geht der Verbrauch auf ~2 mA hoch, reicht
aber immer noch für tagelangen Dauerbetrieb.

## Setup

1. **PlatformIO installieren** (VS Code Extension oder CLI).
2. **Config anlegen**:
   ```bash
   cp include/config.h.example include/config.h
   ```
   Dann `include/config.h` öffnen und WLAN-SSID, WLAN-Passwort sowie
   Moonraker-Host (IP oder mDNS-Name des K1C) eintragen.
   Standard-Port von Moonraker ist `7125`.
3. **Flashen**:
   ```bash
   pio run -t upload
   ```
4. **Serielle Ausgabe** zum Debuggen:
   ```bash
   pio device monitor
   ```
   Hinweis: Während Deep Sleep ist die serielle Verbindung inaktiv – das ist
   normal.

## Inbetriebnahme-Checkliste ⚠

Diese Punkte unbedingt beachten – sonst Fehlfunktion oder Hardware-Schaden:

- [ ] **MT3608 vor Anschluss ans D1 mini auf 5,0 V trimmen.** Poti drehen
      während Multimeter am Ausgang hängt. Höhere Spannung → Wemos-Regler
      überlastet oder ESP8266 beschädigt.
- [ ] **TP4056-Version prüfen:** Das Board muss 4 Lötpads haben
      (`B+ B- OUT+ OUT-`, mit DW01 + FS8205A). Version mit nur 2 Pads führt
      zur Tiefentladung → Zellschaden.
- [ ] **GPIO16 ↔ RST-Brücke setzen**, sonst kein Aufwachen aus Deep Sleep.
- [ ] **Akku-Messung kalibrieren**: Nach erstem Flashen Serial-Monitor
      öffnen, Akku-Spannung mit Multimeter messen, bei Abweichung
      `BATTERY_FULL_V` in [src/main.cpp](src/main.cpp) anpassen.
      Beispiel: Code meldet 4,20 V, Multimeter zeigt 3,95 V →
      neuer Wert = `4.2 * 3.95 / 4.20 ≈ 3.95`.
- [ ] **Last-Kreis am TP4056 nutzen** (`OUT+ / OUT-`, nicht `B+ / B-`),
      damit der Schutz-IC im Lastpfad liegt.

## Bedienung im Alltag

- **Critical-Shutdown nach Tiefentladung:** Der ESP weckt sich **nicht**
  automatisch beim Einstecken des Ladekabels. Nach dem Laden einmal kurz
  den **RST-Taster auf dem D1 mini** drücken.
- **Taster an GPIO14** macht einen Software-Reset (`ESP.restart()`) und
  wirkt nur während der Wake-Phase. Für Hard-Reset aus Deep Sleep: RST am
  D1 mini.

## Moonraker-Endpoint

Abgefragt wird:

```
GET http://<MOONRAKER_HOST>:7125/printer/objects/query?print_stats=state
```

Der Wert unter `result.status.print_stats.state` wird ausgewertet:

- `paused`   → Pause (LED an, Alarm-Piep beim Übergang)
- `complete` → Fertig (LED an, Alarm-Piep beim Übergang – wie Pause)
- `printing` → druckt (LED aus, Deep Sleep)
- `error`    → Drucker-Error (schnelles Flackern, 3 Alarm-Pieps)
- `standby` / `cancelled` → idle (LED aus, Deep Sleep)
- Feld fehlt / ungültige Antwort → „Klipper nicht ready" (Fehler-Blink)

Die Moonraker-API des Creality K1C ist per Default ohne Auth-Token
erreichbar, solange die Anfrage aus dem lokalen Netz kommt.

## Projektstruktur

```
.
├── platformio.ini          # Board d1_mini, ArduinoJson 7
├── include/
│   ├── config.h            # Lokal (gitignored): WLAN + Moonraker
│   └── config.h.example    # Template
├── src/
│   ├── main.cpp            # setup() + loop() - Orchestrierung
│   ├── pins.h              # Pin-Zuordnung + Poll-Intervall
│   ├── types.h             # PrinterState, ButtonEvent, BlinkPattern
│   ├── hw_io.{h,cpp}       # LED / Buzzer / Vibro + Blink-Helper
│   ├── battery.{h,cpp}     # ADC-Messung, Low-Warn, Critical-Shutdown
│   ├── button.{h,cpp}      # Short/Double/Long-Press-Klassifikation
│   ├── rtc_mem.{h,cpp}     # RTC-User-Memory (lastState über Deep Sleep)
│   └── net.{h,cpp}         # WiFi-Connect + Moonraker-HTTP-Query
└── .gitignore
```
