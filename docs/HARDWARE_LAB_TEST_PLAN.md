# Hardware-Labor-Testplan (Schritt fuer Schritt)

Ziel: **Reproduzierbare Hardware-Tests** starten, **ohne fertiges Edge-Impulse-Modell**.
Dafuer reichen zunaechst **Dummy-Telemetrie** ueber ESP-NOW (gültige `CamMessage` /
`TofMessage` / `HeartbeatMessage` laut `libraries/SmartTrafficShared/Protocol.h`).

Vorbedingungen und Compile-Checks: siehe `docs/INTEGRATION_TEST_PLAN.md`.

## Erster Flash (minimal)

1. `libraries/SmartTrafficShared/` im Arduino-Libraries-Pfad (oder `--libraries libraries` bei CLI).
2. `powershell -ExecutionPolicy Bypass -File scripts/compile_sketches.ps1` – baut inkl. `tests/esp_now_dummy_cam`.
3. **Master** flashen (`master/master.ino`), Serial 115200: Zeile `[bring-up] master STA MAC: ...` notieren.
4. Optional `tests/esp_now_dummy_cam/board_config.h`: `MASTER_MAC` auf die Master-MAC setzen (Broadcast `0xFF*6` funktioniert oft ebenfalls).
5. Zweites ESP: `tests/esp_now_dummy_cam/esp_now_dummy_cam.ino` flashen.
6. Am Master muss ca. einmal pro Sekunde `[hw-test] cam node=0x01 ...` erscheinen. Zum Abschalten der Zeilen: in `master/board_config.h` `SMART_TRAFFIC_HW_TEST_LOG` auf `0` setzen.

---

## Rollen

| Symbol | Wer | Typische Aufgaben |
|:------:|:----|:------------------|
| **A** | **Coding Agent** (KI / Repo) | Sketches anpassen, Dummy-Sender, Serial-Parser-Hilfen, Fehleranalyse, Doku |
| **H** | **Du / Monteur** (Hardware vor Ort) | Verdrahtung, Spannung, flashen, Serial Monitor, Beobachtung Ampel/TOF |

Jeder Schritt ist mit **A** und/oder **H** markiert.

---

## Phase 0 – Vorbereitung (noch ohne Ampel-Logik-Stress)

| # | Schritt | A | H |
|:-:|---------|:-:|:-:|
| 0.1 | Repo-Stand: Sketches bauen (`cam_node`, `tof_node`, `master`, `tests/esp_now_dummy_cam`; `scripts/compile_sketches.ps1` oder laut `INTEGRATION_TEST_PLAN`) | A | H |
| 0.2 | `libraries/SmartTrafficShared/` im Arduino-Libraries-Pfad verfügbar (Kopie/Symlink) | A | H |
| 0.3 | **Master-MAC** einmal auslesen (Master flashen, Serial: MAC ausgeben oder aus WiFi-Status) und in **allen** `board_config.h` der Sender eintragen | A | H |
| 0.4 | Gemeinsamer **WiFi-Kanal** (falls im Code/Config relevant) – alle Boards gleich | A | H |
| 0.5 | Stromversorgung: **getrennte stabile 5 V** pro Board oder sauber dimensioniertes Netzteil; **gemeinsame Masse** mit Logik-Level | | H |

**Erfolg:** Alle Sketches bauen; Master zeigt Boot/Loop ohne Crash.

---

## Phase 1 – Master allein (Ampel-Hardware, kein Funk)

| # | Schritt | A | H |
|:-:|---------|:-:|:-:|
| 1.1 | Optional: Minimal-Sketch nur **LedController**-Muster (alle Rot, dann eine Testphase) – *nur falls Master-Sketch noch kein sichtbares Muster ausgibt* | A | |
| 1.2 | Verdraetung **74HC595** laut `docs/GPIO_PLAN.md` (DATA/CLOCK/LATCH, Daisy-Chain, 100 nF pro IC) | | H |
| 1.3 | Master flashen, **visuell**: keine Kurzschlüsse, erwartete Grundzustaende (z. B. definiertes „alle Rot“ nach Boot) | | H |
| 1.4 | **Vier Fussgaenger-Taster** (Pull-up, gegen GND) anschliessen; Serial: Tastendruecke erkennbar | A | H |

**Erfolg:** LEDs schalten plausibel; Taster-Events in Serial sichtbar (falls implementiert).

---

## Phase 2 – Funkpfad ohne Kamera-Modell (Dummy-Cam)

**Idee:** Ein Board sendet **fest codierte** oder langsam wechselnde `CamMessage`-Pakete
(`vehicleCount`, `confidence` >= `CAM_MIN_CONFIDENCE_PERCENT`, `sequenceNumber` hochzaehlen).
Kein Edge Impulse noetig.

| # | Schritt | A | H |
|:-:|---------|:-:|:-:|
| 2.1 | Sketch **`tests/esp_now_dummy_cam`** flashen (zweites ESP). `NODE_ID` / `MASTER_MAC` in `tests/esp_now_dummy_cam/board_config.h` | A | H |
| 2.2 | Optional: weiteres Board mit eigenem `NODE_ID` statt `cam_node` umbauen | A | |
| 2.3 | Dummy-Node flashen, Master Serial: **Empfang** (`[hw-test] cam ...`) | | H |
| 2.4 | Sequenz testen: `vehicleCount` 0 / 3 / 0 wechseln – Master / TrafficModel reagiert (Serial oder Ampel) | A | H |
| 2.5 | **Heartbeat** sichtbar; absichtlich Sender aus → **Timeout** / Moduswechsel laut Blueprint beobachten | | H |

**Erfolg:** Stabil empfangene Pakete; Timeouts und Recovery nachvollziehbar.

---

## Phase 3 – TOF-Node (echte Sensorik)

| # | Schritt | A | H |
|:-:|---------|:-:|:-:|
| 3.1 | PCA9548A + 8× VL53L0X Verdraetung laut `GPIO_PLAN.md` | | H |
| 3.2 | `tof_node` flashen, Serial: **sensorHealth**, Distanzen, `presenceBitmap` | | H |
| 3.3 | Master gleichzeitig: TOF-Pakete ankommen, Fusion mit Dummy-Cam plausibel | A | H |

**Erfolg:** TOF liefert stabile Pakete; Master nutzt TOF in der Logik ohne Crash.

---

## Phase 4 – Mehrere Sender / Last

| # | Schritt | A | H |
|:-:|---------|:-:|:-:|
| 4.1 | Dummy-Cam fuer 0x01–0x03 nacheinander (oder drei Boards mit verschiedenen `NODE_ID`) | A | H |
| 4.2 | Alle neun Sender parallel: Serial auf **Paketverlust**, Modus (WARN/DEGRADED) | A | H |
| 4.3 | Szenario „>3 Cams weg“ bzw. „TOF weg“ laut `INTEGRATION_TEST_PLAN` Safety-Abschnitt | | H |

**Erfolg:** Verhalten entspricht `FailsafeManager` / Blueprint-Erwartung.

---

## Phase 5 – Echte Cam (erst nach Edge-Impulse-Export)

| # | Schritt | A | H |
|:-:|---------|:-:|:-:|
| 5.1 | Edge Impulse Library + `runSmartTrafficInference`-Hook einbinden (laut `cam_node/Inferencer.cpp`) | A | |
| 5.2 | `cam_node` mit echtem `NODE_ID` flashen, Bildqualitaet / FPS / PSRAM pruefen | | H |
| 5.3 | End-to-End Latenz grob messen (Serial-Timestamps Sender vs. Master) | A | H |

**Erfolg:** Sinnvolle `vehicleCount`/`confidence`; System bleibt unter Last stabil.

---

## Pass / Fail Kurz

- **FAIL sofort:** Rauch, heisse ICs, 3,3 V/5 V vertauscht, Kurzschluss an SR-Ausgaengen.
- **FAIL logisch:** Gleichzeitig NS und EW Fahrzeug-Gruen; Gelb/All-Red zu kurz.
- **PASS minimal:** Phase 1 + Phase 2 mit einem Dummy-Sender stabil > 10 min.

---

## Wer macht was – Uebersicht (Zusammenfassung)

| Thema | Coding Agent (A) | Du / Monteur (H) |
|:------|:-----------------|:-----------------|
| Sketches, Dummy-Sender, Protokoll | ja | ggf. flashen |
| `MASTER_MAC`, `NODE_ID`, Build | Anleitung + ggf. Patch | eintragen + kompilieren |
| Verdraetung, Strom, Masse | nur laut Plan pruefen | ja |
| Beobachtung Serial / Ampel | Interpretation, naechster Patch | ja |
| Safety-Szenarien ausloesen | dokumentieren | absichtlich Strom/Sender ziehen |

---

## Naechster sinnvoller Schritt ohne Modell

**Phase 2** (Dummy-Cam ueber ESP-NOW) ist der beste Kompromiss: **Master + Funk + Protokoll**
sind verifiziert, bevor Edge Impulse fertig ist.

Wenn du willst, kann der Coding Agent als naechstes einen kleinen Sketch unter `tests/`
anlegen (z. B. `esp_now_dummy_cam`), der nur Pakete sendet – **liegt vor** unter
`tests/esp_now_dummy_cam/`.
