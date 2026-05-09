# Technical Blueprint - Smart Traffic Control

> Verbindliche technische Spezifikation fuer die Implementierung.
> Abgeleitet aus GPIO_PLAN.md und den abgestimmten Projektentscheidungen.

---

## 1. Abweichungen von frueheren Plandokumenten

| Thema | Frueherer Plan | Jetzt verbindlich |
|:------|:---------------|:-------------------|
| Toolchain | PlatformIO + Arduino Framework | **Arduino IDE** (.ino Sketches) |
| I2C-Multiplexer | TCA9548A (Texas Instruments) | **PCA9548A** (NXP, pin-kompatibel) |
| TOF-Rolle | Entweder Fallback ODER Validierung | **Primaer Validierung, sekundaer Fallback** |

---

## 2. Node-ID Schema

Jedes Board hat eine eindeutige `NODE_ID`, die beim Kompilieren per `#define` gesetzt wird.

| NODE_ID | Rolle | Kreuzung | Richtung | MAC-Suffix (Beispiel) |
|:--------|:------|:---------|:---------|:-----------------------|
| 0x01 | CamNode | A | Nord | wird zur Laufzeit gelesen |
| 0x02 | CamNode | A | Ost | |
| 0x03 | CamNode | A | Sued | |
| 0x04 | CamNode | A | West | |
| 0x05 | CamNode | B | Nord | |
| 0x06 | CamNode | B | Ost | |
| 0x07 | CamNode | B | Sued | |
| 0x08 | CamNode | B | West | |
| 0x10 | TofNode | beide | alle | |
| 0xF0 | Master | - | - | |

Ableitung von Kreuzung und Richtung aus NODE_ID:

```cpp
uint8_t intersection = (nodeId <= 0x04) ? 0 : 1;   // 0=A, 1=B
uint8_t direction    = (nodeId - 1) % 4;             // 0=N, 1=O, 2=S, 3=W
```

---

## 3. Verbindliches ESP-NOW Nachrichtenformat

Alle Structs sind `__attribute__((packed))` um Padding zu vermeiden.

### 3.1 Header (gemeinsam, robust)

```cpp
enum MsgType : uint8_t {
    MSG_CAM_DATA    = 0x01,
    MSG_TOF_DATA    = 0x02,
    MSG_HEARTBEAT   = 0x10,
    MSG_ACK         = 0x20
};

// Versionsrahmen fuer alle Nachrichten
static constexpr uint8_t PROTOCOL_VERSION = 1;
```

### 3.2 CamMessage (11 Bytes)

```cpp
struct CamMessage {
    uint8_t  msgType;        // = MSG_CAM_DATA
    uint8_t  protocolVersion;// = PROTOCOL_VERSION
    uint8_t  nodeId;         // 0x01-0x08
    uint8_t  sequenceNumber; // 0-255, laeuft zyklisch
    uint8_t  vehicleCount;   // 0-255 erkannte Fahrzeuge
    uint8_t  confidence;     // 0-100 (Durchschnitts-Konfidenz in %)
    uint8_t  statusFlags;    // Bitfeld (z.B. camera_ok, infer_ok, psram_ok)
    uint32_t timestamp;      // millis() des Senders
} __attribute__((packed));   // Gesamt: 11 Bytes
```

Kreuzung und Richtung werden NICHT uebertragen, da sie aus `nodeId` ableitbar sind (spart Bytes und verhindert Inkonsistenz).

### 3.3 TofMessage (25 Bytes)

```cpp
struct TofMessage {
    uint8_t  msgType;           // = MSG_TOF_DATA
    uint8_t  protocolVersion;   // = PROTOCOL_VERSION
    uint8_t  nodeId;            // = 0x10
    uint8_t  sequenceNumber;    // 0-255, laeuft zyklisch
    uint8_t  presenceBitmap;    // 8 Bits = 8 Haltelinien (1=Fahrzeug)
    uint16_t distances[8];      // Rohdistanzen in mm (0xFFFF = kein Messwert)
    uint8_t  sensorHealth;      // Bitfeld: 1=Sensor OK, 0=Sensor ausgefallen
    uint8_t  statusFlags;       // Bitfeld (z.B. i2c_ok, mux_ok)
    uint32_t timestamp;         // millis() des Senders
} __attribute__((packed));      // Gesamt: 25 Bytes
```

Bit-Zuordnung `presenceBitmap` und `sensorHealth`:

```
Bit 0: Kreuzung A, Nord    (NODE_ID 0x01)
Bit 1: Kreuzung A, Ost     (NODE_ID 0x02)
Bit 2: Kreuzung A, Sued    (NODE_ID 0x03)
Bit 3: Kreuzung A, West    (NODE_ID 0x04)
Bit 4: Kreuzung B, Nord    (NODE_ID 0x05)
Bit 5: Kreuzung B, Ost     (NODE_ID 0x06)
Bit 6: Kreuzung B, Sued    (NODE_ID 0x07)
Bit 7: Kreuzung B, West    (NODE_ID 0x08)
```

### 3.4 Heartbeat (9 Bytes)

```cpp
struct HeartbeatMessage {
    uint8_t  msgType;        // = MSG_HEARTBEAT
    uint8_t  protocolVersion;// = PROTOCOL_VERSION
    uint8_t  nodeId;
    uint8_t  sequenceNumber; // unabhaengig vom Datensequenzzaehler
    uint8_t  statusFlags;    // Node-Gesundheit kompakt
    uint32_t uptime;         // millis() seit Boot
} __attribute__((packed));   // Gesamt: 9 Bytes
```

Jeder Node sendet alle 1000 ms einen Heartbeat, auch wenn keine neuen Sensordaten vorliegen. Der Master nutzt dies zur Ausfallserkennung.

### 3.5 Empfangszeit und Paketvalidierung im Master (verbindlich)

- Timeout-Berechnung basiert auf **Master-Empfangszeit** (`rxMillis`), nicht auf
  Sender-`timestamp` (Uhren sind nicht synchron).
- `timestamp` wird nur fuer Telemetrie/Diagnose und relative Latenz-Auswertung genutzt.
- Paket wird nur akzeptiert, wenn:
  - `protocolVersion == PROTOCOL_VERSION`
  - erwartete Laenge fuer `msgType` passt
  - `sequenceNumber` nicht veraltet ist (pro `nodeId` modulo 256)
- Bei Versionskonflikt oder haeufigen Sequence-Fehlern: Node als `WARN` markieren
  und im Debug-Log explizit ausgeben.

---

## 4. Timeout- und Schwellwerte

### 4.1 Kommunikation

| Parameter | Wert | Begruendung |
|:----------|:-----|:------------|
| CAM_SEND_INTERVAL | 200 ms | ~5 Hz, reicht fuer fluessige Reaktion |
| TOF_SEND_INTERVAL | 100 ms | ~10 Hz, TOF ist schneller als Kamera |
| HEARTBEAT_INTERVAL | 1000 ms | Lebenszeichen zwischen Daten-Paketen |
| NODE_TIMEOUT_WARN | 1000 ms | Erste Warnstufe: 1 Heartbeat verpasst |
| NODE_TIMEOUT_DEGRADE | 3000 ms | Modus-Degradierung fuer diesen Node |
| NODE_TIMEOUT_FAIL | 10000 ms | Node gilt als ausgefallen |
| MASTER_LOOP_TARGET | 10 ms | Ziel-Zykluszeit des Master-Loops |

Wichtig: `NODE_TIMEOUT_*` bezieht sich auf `nowMasterMs - lastRxMs[nodeId]`.

### 4.2 Ampelphasen-Timing

| Parameter | Wert | Begruendung |
|:----------|:-----|:------------|
| MIN_GREEN_TIME | 3000 ms | Sicherheits-Minimum |
| DEFAULT_GREEN_TIME | 8000 ms | Standard ohne adaptive Daten |
| MAX_GREEN_TIME | 15000 ms | Obere Schranke |
| YELLOW_TIME | 3000 ms | Fest (Sicherheitsvorschrift) |
| ALL_RED_CLEARANCE | 1000 ms | Raeumzeit: alle Ampeln rot |
| PED_PRESTART_DELAY | 1000 ms | Fussgaenger-Vorlaufzeit nach Fahrzeug-Gruen |
| PED_MIN_GREEN | 5000 ms | Mindest-Gruenzeit Fussgaenger |
| PED_MAX_WAIT | 15000 ms | Max. Wartezeit bevor Phasenwechsel erzwungen |

### 4.3 Sensorik

| Parameter | Wert | Begruendung |
|:----------|:-----|:------------|
| TOF_PRESENCE_THRESHOLD | 50 mm | Distanz unter der ein Fahrzeug erkannt wird |
| CAM_MIN_CONFIDENCE | 60 % | Unter diesem Wert wird das Ergebnis verworfen |
| DEBOUNCE_TIME | 50 ms | Software-Debounce fuer Taster |

---

## 5. Master State Machine

### 5.1 Betriebsmodus-Transitionen (ModeController)

```
                    ┌──────────────────────────────────────────────┐
                    │                                              │
        Boot        │                                              ▼
         │          │    ┌─────────┐   alle Cams OK    ┌────────────────┐
         ▼          │    │  NIGHT  │◄──────────────────►│     NORMAL     │
    ┌─────────┐     │    └────┬────┘  Aktivitaet < 60s  └───────┬────────┘
    │  INIT   │─────┘         │                                 │
    └─────────┘               │                                 │
         alle Nodes           │ >3 Cam-Nodes                    │ >3 Cam-Nodes
         antworten            │ timeout                         │ timeout
                              ▼                                 ▼
                        ┌───────────┐                     ┌───────────┐
                        │ DEGRADED  │                     │ DEGRADED  │
                        │ (TOF-only)│                     │ (TOF-only)│
                        └─────┬─────┘                     └─────┬─────┘
                              │                                 │
                              │ TOF-Node timeout                │
                              ▼                                 ▼
                        ┌──────────────┐                  ┌──────────────┐
                        │ TIMER_FALLBK │                  │ TIMER_FALLBK │
                        │ (feste 10s)  │                  │ (feste 10s)  │
                        └──────┬───────┘                  └──────┬───────┘
                               │                                 │
                               │ Master-interne Fehler           │
                               ▼                                 ▼
                        ┌────────────┐                    ┌────────────┐
                        │  FAILSAFE  │                    │  FAILSAFE  │
                        │ (Blinken)  │                    │ (Blinken)  │
                        └────────────┘                    └────────────┘
```

**Rueckweg:** Jeder degradierte Modus kehrt automatisch zum hoeheren Modus zurueck,
sobald die entsprechenden Nodes wieder antworten (3 aufeinanderfolgende gueltige Pakete).

### 5.2 Intersection State Machine (pro Kreuzung)

```
    ┌──────────────┐
    │  GREEN_NS    │  (Nord-Sued gruen, Ost-West rot)
    │  duration:   │  (adaptiv: 3-15s)
    │  adaptive    │
    └──────┬───────┘
           │ Timer abgelaufen ODER Sofort-Umschaltung
           ▼
    ┌──────────────┐
    │  YELLOW_NS   │  (Nord-Sued gelb)
    │  fixed: 3s   │
    └──────┬───────┘
           │
           ▼
    ┌──────────────┐
    │  ALL_RED     │  (alle rot, Raeumzeit)
    │  fixed: 1s   │
    └──────┬───────┘
           │
           ├─── Fussg. angefordert? ──► PED_PRESTART (1s) ──┐
           │                                                 │
           ▼                                                 ▼
    ┌──────────────┐                                  ┌──────────────┐
    │  GREEN_EW    │  (Ost-West gruen, Nord-Sued rot) │  GREEN_EW    │
    │  duration:   │◄─────────────────────────────────┘  + Fussg.    │
    │  adaptive    │                                     Gruppe NS   │
    └──────┬───────┘                                     gruen       │
           │                                             └──────┬────┘
           │ Timer abgelaufen                                   │
           ▼                                                    │
    ┌──────────────┐                                            │
    │  YELLOW_EW   │◄───────────────────────────────────────────┘
    │  fixed: 3s   │
    └──────┬───────┘
           │
           ▼
    ┌──────────────┐
    │  ALL_RED     │
    │  fixed: 1s   │
    └──────┬───────┘
           │
           ▼
    (zurueck zu GREEN_NS, ggf. mit PED_PRESTART)
```

---

## 6. Safety-Policy

### 6.1 Regeln (Prioritaet absteigend)

1. **Niemals konfliktierende Gruenphasen** (durch State Machine strukturell garantiert).
2. **Mindestzeiten sind hart:** MIN_GREEN, YELLOW, ALL_RED werden niemals verkuerzt.
3. **Im Zweifel Zustand halten:** Bei uneindeutigen/fehlenden Signalen bleibt die
   aktuelle Phase bestehen bis mindestens `MIN_GREEN_TIME` und hoechstens
   `MAX_GREEN_TIME`; danach erzwungener sicherer Uebergang
   `YELLOW -> ALL_RED -> TIMER_FALLBACK`.
4. **Degradierung vor Abschaltung:** NORMAL -> DEGRADED -> TIMER_FALLBACK -> FAILSAFE
   (stufenweise, nie uebersprungen ausser bei kritischem Fehler).
5. **Recovery ist moeglich:** 3 aufeinanderfolgende gueltige Pakete eines Nodes
   setzen seinen Status auf OK und ermoeglichen Rueckkehr zum hoeheren Modus.

### 6.2 Cam-TOF-Validierung

Im NORMAL-Modus:

```
FUER jede Haltelinie i (0-7):
    cam_count  = CamMessage[i].vehicleCount
    tof_present = (presenceBitmap >> i) & 1

    WENN cam_count > 0 UND tof_present:
        -> Hohe Konfidenz: Fahrzeug bestaetigt (beide Quellen einig)

    WENN cam_count > 0 UND NICHT tof_present:
        -> Mittlere Konfidenz: nur Kamera sieht Fahrzeug
        -> Verwende Kamera-Wert (FOMO erkennt auch weiter entfernte Autos)

    WENN cam_count == 0 UND tof_present:
        -> Mittlere Konfidenz: nur TOF erkennt Praesenz
        -> Zaehle als 1 Fahrzeug (konservativ)

    WENN cam_count == 0 UND NICHT tof_present:
        -> Hohe Konfidenz: kein Fahrzeug
```

---

## 7. Arduino IDE Projektstruktur

### 7.1 Ordnerlayout

```
smart-traffic-control/
│
├── libraries/
│   └── SmartTrafficShared/          ◄── Arduino Library (shared code)
│       ├── library.properties
│       ├── SmartTrafficShared.h     ◄── Umbrella-Header
│       ├── Protocol.h               ◄── Nachrichtenformate (Structs, Enums)
│       ├── BaseNode.h               ◄── Abstrakte Basisklasse
│       ├── BaseNode.cpp
│       ├── EspNowHelper.h           ◄── ESP-NOW Init/Send Hilfsfunktionen
│       ├── EspNowHelper.cpp
│       └── Config.h                 ◄── Gemeinsame Defaults und Schwellwerte
│
├── master/
│   ├── master.ino                   ◄── setup() + loop(), MasterNode instanziieren
│   ├── MasterNode.h / .cpp          ◄── : BaseNode
│   ├── DataReceiver.h / .cpp        ◄── ESP-NOW Empfang -> Queue -> EventBus
│   ├── SensorEventBus.h / .cpp      ◄── Observer: Daten an Listener verteilen
│   ├── TrafficModel.h / .cpp        ◄── Aktueller Verkehrszustand (ISensorObserver)
│   ├── ModeController.h / .cpp      ◄── Strategy-Verwaltung + Transitionen
│   ├── ITrafficStrategy.h           ◄── Interface
│   ├── NormalStrategy.h / .cpp
│   ├── DegradedStrategy.h / .cpp
│   ├── TimerFallbackStrategy.h / .cpp
│   ├── FailsafeStrategy.h / .cpp
│   ├── IntersectionController.h / .cpp  ◄── State Machine (pro Kreuzung)
│   ├── PhaseState.h / .cpp          ◄── Alle Phasen-States (Green, Yellow, AllRed, PedPrestart)
│   ├── LedController.h / .cpp       ◄── 74HC595 Shift-Register Ansteuerung
│   ├── ButtonReader.h / .cpp        ◄── Taster mit Debounce
│   ├── FailsafeManager.h / .cpp     ◄── Timeout-Erkennung, Modus-Trigger
│   ├── PedestrianManager.h / .cpp   ◄── Anforderungen + Wartezeiten
│   └── board_config.h               ◄── NODE_ID, Pin-Definitionen Master
│
├── cam_node/
│   ├── cam_node.ino                 ◄── setup() + loop(), CamNode instanziieren
│   ├── CamNode.h / .cpp             ◄── : BaseNode
│   ├── CameraDriver.h / .cpp        ◄── Kamera-Init + Capture
│   ├── Inferencer.h / .cpp          ◄── Edge Impulse FOMO Aufruf
│   └── board_config.h               ◄── NODE_ID (0x01-0x08), MASTER_MAC
│
├── tof_node/
│   ├── tof_node.ino                 ◄── setup() + loop(), TofNode instanziieren
│   ├── TofNode.h / .cpp             ◄── : BaseNode
│   ├── TofSensorArray.h / .cpp      ◄── PCA9548A + 8x VL53L0X Auslesen
│   └── board_config.h               ◄── NODE_ID (0x10), MASTER_MAC, I2C-Pins
│
└── docs/
    └── (bestehende Dokumentation)
```

### 7.2 Arduino Library: SmartTrafficShared

Installation: Ordner `libraries/SmartTrafficShared/` in den Arduino-Libraries-Pfad
kopieren oder verlinken (typisch: `~/Arduino/libraries/`).

Arduino-IDE Hinweis (wichtig):

- Der Ordner im Repo dient als **Source of Truth**.
- Fuer lokales Bauen muss `SmartTrafficShared` im Sketchbook-`libraries` Pfad liegen
  (Copy, Symlink oder Junction).
- Bei Teamarbeit nach Aenderungen in der Shared Library immer kurz einen
  Beispiel-Sketch kompilieren, um Library-Aufloesung zu verifizieren.

`library.properties`:

```
name=SmartTrafficShared
version=1.0.0
author=Smart Traffic Team
maintainer=Smart Traffic Team
sentence=Shared protocol and base classes for Smart Traffic Control
paragraph=Contains ESP-NOW message structs, BaseNode template, and common config.
category=Communication
url=
architectures=esp32
```

### 7.3 board_config.h (pro Sketch)

Jeder Sketch hat eine eigene `board_config.h`, die vor dem Flashen angepasst wird.

Beispiel `cam_node/board_config.h`:

```cpp
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

// ====== DIESE WERTE VOR DEM FLASHEN ANPASSEN ======
#define NODE_ID          0x01    // 0x01-0x08 je nach Position
// ===================================================

// Master-MAC (fuer ESP-NOW Unicast)
// Muss einmalig vom Master ausgelesen und hier eingetragen werden
#define MASTER_MAC {0xXX, 0xXX, 0xXX, 0xXX, 0xXX, 0xXX}

#endif
```

---

## 8. Adaptive Steuerungslogik (Detail)

### 8.1 Gruenzeitberechnung

```cpp
uint32_t calculateGreenTime(uint8_t currentCount, uint8_t waitingCount,
                            bool pedRequested, uint32_t pedWaitTime) {

    // Fussgaenger-Erzwingung hat Vorrang
    if (pedRequested && pedWaitTime > PED_MAX_WAIT) {
        return MIN_GREEN_TIME;
    }

    // Kein Verkehr auf aktueller Seite -> sofort wechseln
    if (currentCount == 0 && waitingCount > 0) {
        return MIN_GREEN_TIME;
    }

    // Beide Seiten leer -> Standardzeit
    if (currentCount == 0 && waitingCount == 0) {
        return DEFAULT_GREEN_TIME;
    }

    // Verhaeltnis-basierte Berechnung
    float ratio = (float)waitingCount / max((float)currentCount, 1.0f);

    if (ratio > 2.0f) {
        return MIN_GREEN_TIME;       // Wartende >> Aktuelle: schnell wechseln
    } else if (ratio < 0.5f) {
        return MAX_GREEN_TIME;       // Aktuelle >> Wartende: laenger gruen
    } else {
        return DEFAULT_GREEN_TIME;   // Ausgeglichen: Standard
    }
}
```

### 8.2 Gruene Welle (kreuzungsuebergreifend)

Wenn Kreuzung A auf Nord-Sued-Gruen schaltet, plant Kreuzung B denselben
Wechsel mit einer konfigurierbaren Verzoegerung:

```cpp
#define GREEN_WAVE_DELAY_MS  2000  // Abhaengig von Strassenlaenge im Modell
```

Die Verzoegerung wird nur angewendet, wenn Kreuzung B nicht bereits in einer
Sicherheitsphase (Yellow/AllRed) steckt.

---

## 9. Datenfluss pro Master-Zyklus (Zusammenfassung)

```
1. DataReceiver: ESP-NOW Callback fuellt FreeRTOS Queue
2. DataReceiver.process(): Queue leeren, MessageFactory parsen
3. SensorEventBus: notifyCameraData() / notifyTofData() / notifyTimeout()
4. TrafficModel: aktualisiert vehicleCounts + presenceBitmap pro Richtung
5. FailsafeManager: prueft Timeouts, setzt nodeStatus[]
6. ModeController: evaluateMode() -> waehlt Strategy
7. Strategy.evaluate(): berechnet PhaseDecision pro Kreuzung
8. IntersectionController[0..1]: update() -> State Machine ticken
9. LedController: flush via SPI/Register-Pfad -> 74HC595 aktualisieren
10. ButtonReader: schneller GPIO-Read (kein digitalRead im Hot-Path) -> PedestrianManager aktualisieren

Zielzeit: < 10ms pro Zyklus
```

---

## 10. Timing-Optimierungsstrategie (verbindlich)

Ziel: Maximale Reaktionsgeschwindigkeit bei stabiler Safety-Logik.  
Grundsatz: Kritische Pfade vermeiden Arduino-High-Level-I/O, wenn schneller
und sicher wartbar per Register/Spezialhardware umsetzbar.

### 10.1 GPIO/Shift-Register Ansteuerung

- Keine `digitalWrite()`/`digitalRead()` im Hot-Path der Loop.
- `LedController` nutzt direkte Registerzugriffe (`GPIO.out_w1ts`, `GPIO.out_w1tc`)
  fuer DATA/CLOCK/LATCH oder alternativ `gpio_set_level()` aus ESP-IDF-Schicht.
- Optional bevorzugt: SPI-Hardware fuer 74HC595 (`SPI.transfer()` / `SPI.writeBytes()`)
  statt bitweisem Shiften per GPIO, um Latch-Zeit zu minimieren.
- LED-Update nur bei Zustandsaenderung (`dirty flag`), nicht in jedem Zyklus erzwingen.

### 10.2 Empfang und Verarbeitung

- ESP-NOW Callback bleibt minimal (nur Queue-Push), keine Logik im Callback.
- Callback und Queue-Handler in IRAM-freundlicher Form halten (`IRAM_ATTR` wo noetig).
- Keine dynamische Allokation (`new`, `malloc`) im Laufbetrieb; statische Puffer/Pools.
- Nachrichtenlaengen per `constexpr` validieren, Parsing branch-arm halten.

### 10.3 Loop- und Algorithmus-Optimierung

- Zeitkritische Konstanten als `constexpr` statt Runtime-Berechnung.
- `float` nur wo fachlich zwingend; sonst integerbasierte Verhaeltnisse nutzen.
- Intersection-Update mit festen kleinen Arrays statt container-lastiger Strukturen.
- Nur betroffene Kreuzung/Phase neu bewerten, wenn neue Daten oder Timer-Event vorliegt.

### 10.4 Sensor-/Node-Timing

- Cam-Nodes mit festem Sendetakt + kleinem Jitter pro Node starten, um Burst-Spitzen
  am Master zu reduzieren.
- TOF-Node liest Kanaele in fester Reihenfolge und sendet nur ein kompaktes Sammelpaket.
- Heartbeat und Sensordaten koordiniert senden (Heartbeat aussetzen, wenn kurz zuvor
  Sensordaten gesendet wurden), damit Funklast sinkt.

### 10.5 Messung und Nachweis

- Mikro-Benchmark-Marker pro Pipeline-Stufe (`t_rx`, `t_parse`, `t_strategy`, `t_io`).
- Telemetrie-Ausgabe im Debug-Build: min/avg/max Zykluszeit und 99th percentile.
- Timing-Regression gilt als Fehler, wenn Master-Loop > 10 ms ueber definierte
  Messfenster oder wenn End-to-End > 500 ms verletzt wird.

### 10.6 Dual-Core Nutzung (ESP32-S3, soweit moeglich)

Ziel: Funkstack und schwere Arbeit entkoppeln, ohne die Safety-Logik zu verteilen.

**Master (verbindlich anstreben):**

- **Core 0:** Netzwerkpfad – WiFi/ESP-NOW bleibt dem Systemstack zugeordnet; ESP-NOW
  Callback bleibt minimal (nur in Queue legen). Optional: dedizierter Task auf Core 0
  nur fuer `processQueue()` / leichte Deserialisierung.
- **Core 1:** Steuerlogik – `TrafficModel`, `ModeController`, `IntersectionController`,
  `PedestrianManager`, `LedController`, Taster-Debounce und alle zeitkritischen
  Entscheidungen laufen in einem (oder wenigen) Tasks mit fester Prioritaet auf Core 1.
- Synchronisation nur ueber FreeRTOS-Queues/Mutexe; keine blockierenden Operationen
  im Callback; klare Ownership-Regeln, damit keine Doppel-Ausgabe auf die Shift-Register.
- **Single Writer Regel:** Nur ein Task darf LED-/Shift-Register schreiben.
- **Model Ownership:** Nur der Core-1-Control-Task darf den globalen Steuerzustand mutieren.

**TOF-Node (verbindlich anstreben):**

- **Core 0:** ESP-NOW Send/WiFi-Stack; ggf. kleiner Task fuer Heartbeat-Koordination.
- **Core 1:** Sensorpfad – PCA9548A-Kanalwahl, VL53L0X-Messungen, Aufbau von
  `TofMessage` in einem Task mit konfigurierbarer Periodizitaet.
- Ergebnis in Queue an den Send-Task geben, damit I2C und Funk nicht im selben
  kritischen Pfad vermischt werden.

**Cam-Nodes (Ziel, abhaengig von Edge Impulse):**

- **Soll:** Beide Kerne nutzen – z. B. Core 0: Kamera-Capture/DMA und Netzwerk,
  Core 1: Inferenz und Paketaufbau, oder umgekehrt je nach SDK- und Pin-Timing.
- **Ist nach Export:** Der von Edge Impulse generierte Inferenz-Code (und ggf.
  `run_classifier`) kann intern bereits Tasks nutzen oder bestimmte Kerne erwarten.
  Nach dem ersten erfolgreichen Modell-Export: Aufteilung messen und dokumentieren;
  falls das SDK alles auf einem Kern serialisiert, bleibt Dual-Core optional bis
  eine Anpassung der EI-Integration moeglich ist.
- Konkrete Pin-/Core-Zuordnung erst nach Stabilitaetstest festnageln (Kamera und
  PSRAM sind timing-sensitiv).

---

## 11. Naechste Schritte (Implementierungsreihenfolge)

1. **SmartTrafficShared Library** erstellen (Protocol.h, BaseNode, EspNowHelper, Config.h)
2. **cam_node Sketch** (simpelster Node: Capture -> Inference -> Send)
3. **tof_node Sketch** (PCA9548A + VL53L0X -> Send)
4. **master Sketch** (Empfang -> Model -> Strategy -> State Machine -> LEDs)
5. **Integration & Test** (alle Nodes zusammen, Safety-Szenarien durchspielen)

---

## 12. Restrisiken und Gegenmassnahmen

| Risiko | Auswirkung | Gegenmassnahme |
|:-------|:-----------|:---------------|
| Edge-Impulse Modell laeuft langsamer als erwartet | Cam-Zyklus wird zu langsam, End-to-End steigt | Modellgroesse frueh benchmarken, ggf. kleinere Input-Aufloesung und/oder geringere Inferenzfrequenz |
| ESP-NOW Paketkollisionen bei 9 Sendern | Verlorene Pakete, instabile Entscheidungen | Sendejitter pro Node, Sequence-Checks, Fallback auf TOF/Timer |
| Dual-Core Race Conditions | Sporadische Fehlzustande, schwer reproduzierbar | Queue-only Architektur, Single Writer Regeln, Ownership klar im Code markieren |
| Arduino-IDE Library-Pfad inkonsistent im Team | Build-Probleme trotz korrektem Code | Setup-Anleitung + kurzer Build-Check pro Pull |
| Timing-Optimierung reduziert Lesbarkeit zu stark | Wartbarkeit sinkt | Fast-Path kapseln (`FastGpio`/`LedController`), klare Kommentare nur an kritischen Stellen |
