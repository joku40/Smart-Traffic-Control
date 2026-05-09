# Smart Traffic Control - GPIO & Hardware-Verdrahtungsplan

## Designprinzip: Parallelschaltung + Shift-Register

Gegenueberliegende Ampeln (Nord+Sued, Ost+West) zeigen bei einer 2-Phasen-Kreuzung
immer das gleiche Signal. Ebenso schalten alle Fussgaenger-Uebergaenge einer Gruppe
gleichzeitig. Dadurch werden LEDs und Taster parallel geschaltet.

Die LED-Ausgaenge laufen ueber 74HC595 Shift-Register (Daisy-Chain). Diese koennen
pro Ausgang mehr Strom liefern als ein einzelner ESP32-GPIO und benoetigen nur
3 Pins am Master fuer beliebig viele Ausgaenge.

**Ergebnis: Nur 7 GPIO-Pins am Master belegt (3 Shift-Register + 4 Taster).**

---

## Master-Controller (ESP32-S3)

### LED-Ausgaenge: 3x 74HC595 Shift-Register (Daisy-Chain)

**GPIO-Pins am ESP32-S3 fuer Shift-Register:**

| Pin-Funktion | GPIO (Vorschlag) |
|:-------------|:-----------------|
| SR_DATA (SER / DS) | GPIO 11 |
| SR_CLOCK (SRCLK / SH_CP) | GPIO 12 |
| SR_LATCH (RCLK / ST_CP) | GPIO 13 |

**3 Register = 24 Ausgaenge (20 genutzt, 4 Reserve)**

Bit-Zuordnung (Bit 0 = erstes Bit das reingeschoben wird, Bit 23 = letztes):

```
=== Register 1 (Byte 0): Fahrzeug-Ampeln Kreuzung A ===
Bit 0:  Kreuzung A, Nord+Sued ROT      (2 rote LEDs parallel)
Bit 1:  Kreuzung A, Nord+Sued GELB     (2 gelbe LEDs parallel)
Bit 2:  Kreuzung A, Nord+Sued GRUEN    (2 gruene LEDs parallel)
Bit 3:  Kreuzung A, Ost+West ROT       (2 rote LEDs parallel)
Bit 4:  Kreuzung A, Ost+West GELB      (2 gelbe LEDs parallel)
Bit 5:  Kreuzung A, Ost+West GRUEN     (2 gruene LEDs parallel)
Bit 6:  (Reserve)
Bit 7:  (Reserve)

=== Register 2 (Byte 1): Fahrzeug-Ampeln Kreuzung B ===
Bit 8:  Kreuzung B, Nord+Sued ROT      (2 rote LEDs parallel)
Bit 9:  Kreuzung B, Nord+Sued GELB     (2 gelbe LEDs parallel)
Bit 10: Kreuzung B, Nord+Sued GRUEN    (2 gruene LEDs parallel)
Bit 11: Kreuzung B, Ost+West ROT       (2 rote LEDs parallel)
Bit 12: Kreuzung B, Ost+West GELB      (2 gelbe LEDs parallel)
Bit 13: Kreuzung B, Ost+West GRUEN     (2 gruene LEDs parallel)
Bit 14: (Reserve)
Bit 15: (Reserve)

=== Register 3 (Byte 2): Fussgaenger-Ampeln beide Kreuzungen ===
Bit 16: Kreuzung A, Fussg. Gruppe NS ROT    (4 rote LEDs parallel)
Bit 17: Kreuzung A, Fussg. Gruppe NS GRUEN  (4 gruene LEDs parallel)
Bit 18: Kreuzung A, Fussg. Gruppe OW ROT    (4 rote LEDs parallel)
Bit 19: Kreuzung A, Fussg. Gruppe OW GRUEN  (4 gruene LEDs parallel)
Bit 20: Kreuzung B, Fussg. Gruppe NS ROT    (4 rote LEDs parallel)
Bit 21: Kreuzung B, Fussg. Gruppe NS GRUEN  (4 gruene LEDs parallel)
Bit 22: Kreuzung B, Fussg. Gruppe OW ROT    (4 rote LEDs parallel)
Bit 23: Kreuzung B, Fussg. Gruppe OW GRUEN  (4 gruene LEDs parallel)
```

### Fussgaenger-Taster: 4 Eingaenge (direkt GPIO)

| GPIO | Funktion | Physische Taster |
|:-----|:---------|:-----------------|
| GPIO 4 | Kreuzung A, Gruppe NS Anforderung | 4 Taster parallel |
| GPIO 5 | Kreuzung A, Gruppe OW Anforderung | 4 Taster parallel |
| GPIO 6 | Kreuzung B, Gruppe NS Anforderung | 4 Taster parallel |
| GPIO 7 | Kreuzung B, Gruppe OW Anforderung | 4 Taster parallel |

**Beschaltung:** Taster gegen GND mit internem Pull-up (INPUT_PULLUP).
Druecken = LOW-Signal. Software-Debounce: 50ms.

### ESP-NOW Kommunikation

| Pin-Funktion | GPIO |
|:-------------|:-----|
| WiFi (intern) | Keine externe Verdrahtung noetig |

### Pin-Zusammenfassung Master

| Funktion | Pins | Anzahl |
|:---------|:-----|:-------|
| Shift-Register (DATA, CLOCK, LATCH) | GPIO 11, 12, 13 | 3 |
| Taster | GPIO 4, 5, 6, 7 | 4 |
| **Gesamt belegt** | | **7** |
| Frei fuer Debug/Erweiterung | ~33 Pins | |

---

## TOF-Slave (ESP32-S3)

### Option A: PCA9548A I2C-Multiplexer (bevorzugt)

| Pin-Funktion | GPIO |
|:-------------|:-----|
| I2C SDA | GPIO 8 |
| I2C SCL | GPIO 9 |

**Kanal-Zuordnung:**

```
PCA9548A Kanal 0: VL53L0X - Kreuzung A, Nord
PCA9548A Kanal 1: VL53L0X - Kreuzung A, Ost
PCA9548A Kanal 2: VL53L0X - Kreuzung A, Sued
PCA9548A Kanal 3: VL53L0X - Kreuzung A, West
PCA9548A Kanal 4: VL53L0X - Kreuzung B, Nord
PCA9548A Kanal 5: VL53L0X - Kreuzung B, Ost
PCA9548A Kanal 6: VL53L0X - Kreuzung B, Sued
PCA9548A Kanal 7: VL53L0X - Kreuzung B, West
```

### Option B: XSHUT-Pin Methode (kein extra IC)

| Pin-Funktion | GPIO |
|:-------------|:-----|
| I2C SDA | GPIO 8 |
| I2C SCL | GPIO 9 |
| XSHUT Sensor 0 (A-Nord) | GPIO 4 |
| XSHUT Sensor 1 (A-Ost) | GPIO 5 |
| XSHUT Sensor 2 (A-Sued) | GPIO 6 |
| XSHUT Sensor 3 (A-West) | GPIO 7 |
| XSHUT Sensor 4 (B-Nord) | GPIO 15 |
| XSHUT Sensor 5 (B-Ost) | GPIO 16 |
| XSHUT Sensor 6 (B-Sued) | GPIO 17 |
| XSHUT Sensor 7 (B-West) | GPIO 18 |

**Boot-Sequenz:** Alle XSHUT LOW -> einen nach dem anderen HIGH ziehen
und per I2C neue Adresse (0x30-0x37) zuweisen.

---

## Kamera-Node (ESP32-S3 Cam)

Die Kamera-Pins sind durch das Cam-Modul fest belegt.
Keine zusaetzliche externe Verdrahtung noetig (ESP-NOW nutzt WiFi intern).

---

## Verdrahtungshinweise

### 74HC595 und parallele LEDs

Der 74HC595 kann pro Ausgang ca. 70mA (absolutes Maximum), empfohlen ~20-35mA.

- **Fahrzeug-LEDs (2 parallel pro Ausgang):**
  470 Ohm Vorwiderstand pro LED -> ~7mA pro LED -> 14mA pro SR-Ausgang (sicher)

- **Fussgaenger-LEDs (4 parallel pro Ausgang):**
  470 Ohm Vorwiderstand pro LED -> ~7mA pro LED -> 28mA pro SR-Ausgang (sicher)

Bei 7mA sind moderne LEDs (besonders diffuse 5mm oder 3mm) fuer ein
Miniaturmodell in Innenraeumen hell genug. Falls mehr Helligkeit gewuenscht:
330 Ohm -> ~10mA pro LED.

**Wichtig:** Jede LED bekommt ihren EIGENEN Vorwiderstand, auch wenn sie
parallel geschaltet sind. So teilt sich der Strom gleichmaessig auf.

### Verdrahtungsschema 74HC595 -> LEDs

```
                   74HC595
                 ┌─────────┐
   ESP32 GPIO11 ─┤ SER  Q0 ├─── [470R] ── LED1a ──┐
   ESP32 GPIO12 ─┤ SRCLK   │                       ├── GND
   ESP32 GPIO13 ─┤ RCLK Q1 ├─── [470R] ── LED1b ──┘  (2 LEDs parallel)
            VCC ─┤ VCC  Q2 ├─── ...
            GND ─┤ GND  Q3 ├─── ...
                 │      Q4 ├───
                 │      Q5 ├───
                 │      Q6 ├───
            Zu   │      Q7 ├───
         SR #2 ──┤ QH'     │
                 └─────────┘
```

LEDs werden als Strom-Senke geschaltet:
- SR-Ausgang HIGH -> Strom fliesst durch Widerstand -> LED -> GND
- SR-Ausgang LOW -> LED aus

### Parallel geschaltete Taster

- Alle 4 Taster einer Gruppe zwischen GPIO und GND
- Interner Pull-up am ESP32 zieht auf HIGH
- Beliebiger Taster-Druck zieht auf LOW
- Kein Konflikt moeglich (alle ziehen in gleiche Richtung)

---

## Stueckliste

| Bauteil | Anzahl | Zweck |
|:--------|:-------|:------|
| 74HC595 (Shift-Register) | 3 | LED-Ausgaenge am Master (20 genutzt, 4 Reserve) |
| VL53L0X (TOF-Sensor) | 8 | Fahrzeug-Praesenz an Haltelinien |
| PCA9548A (I2C-Multiplexer) | 1 (optional) | 8x VL53L0X am TOF-Slave |
| Widerstand 470 Ohm | 56 | Vorwiderstaende LEDs (24 Fahrzeug + 32 Fussgaenger) |
| Kondensator 100nF | 3 | Entkopplung Shift-Register (einer pro IC) |
| LEDs rot | 24 | 8 Fahrzeug-Ampeln + 16 Fussgaenger-Signale |
| LEDs gelb | 8 | 8 Fahrzeug-Ampeln |
| LEDs gruen | 24 | 8 Fahrzeug-Ampeln + 16 Fussgaenger-Signale |
| Taster | 16 | Fussgaenger-Anforderung (je 4 parallel pro Gruppe) |
