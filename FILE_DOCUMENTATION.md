# Datei-Dokumentation - Smart Traffic Control

Dieses Dokument beschreibt alle Dateien im Projekt und deren Zweck.

---

## Root-Verzeichnis

### FILE_DOCUMENTATION.md
Diese Datei. Zentraler Index aller Projektdateien.

### .env
Enthaelt sensible Umgebungsvariablen fuer lokale Skripte (aktuell `EI_API_KEY`).
Wird vom Upload-Skript automatisch geladen, wenn kein `--api-key` angegeben wird.
Nicht versionieren; Vorlage: `.env.example`.

### .env.example
Vorlage fuer lokale `.env` (nur Platzhalter, keine echten Keys).

### .gitignore
Git-Ignore-Regeln fuer lokale Secrets, Python-Cache-Dateien und editor- oder
betriebssystemspezifische Metadaten. Verhindert insbesondere, dass `.env` und
`dataset_creation/main/wifi_secrets.h` versehentlich committed werden.

---

## scripts/ - Lokale Hilfsskripte

### scripts/compile_sketches.ps1
PowerShell-Hilfsskript fuer lokale Arduino-CLI Compile-Checks. Kompiliert
standardmaessig `cam_node`, `tof_node`, `master` und `tests/esp_now_dummy_cam`
mit dem ESP32-S3 FQBN und bindet die lokale `libraries/` Struktur ein. Nutzt bei
fehlendem PATH-Eintrag optional die in der Arduino IDE gebuendelte
`arduino-cli.exe`.

---

## hardware_tests/ - Hardware-Bring-up Sketches

### hardware_tests/tof_master_link_test/README.md
Dokumentation PCA9548A-Verdrahtung, Kanalzuordnung und Ablauf fuer TOF-ESP-NOW-LED-Test
am Master.

### hardware_tests/tof_mux_serial_test/tof_mux_serial_test.ino
Lokaler MUX+VL53L0X-Test ohne Funk: Serial-Ausgabe aller 8 Distanzen und Praesenz bei
<= 10 mm. Nutzt `tof_node`-Treiberdateien. I2C: SDA 8, SCL 9, MUX 0x70.

### hardware_tests/tof_mux_serial_test/flash.ps1
Flasht den TOF-Serial-Test per Arduino CLI.

### hardware_tests/master_tof_presence_led_test/master_tof_presence_led_test.ino
Master-ESP-NOW-Empfaenger: TOF-Kanal 0..7 je eine Ampel (G/Y/R), bei Distanz <= 70 mm
alle drei Farben an. Shift-Bits 0-15 (ohne 11) und GPIO 4-6, 42-40, 39-37.
Druckt STA-MAC fuer `tof_node/board_config.h`.

### hardware_tests/master_tof_presence_led_test/flash.ps1
Flasht den Master-TOF-LED-Test per Arduino CLI.

### hardware_tests/shift_register_daisy_led_test/shift_register_daisy_led_test.ino
Standalone ESP32-S3 Sketch: zwei 74HC595 (Bit 11 / IC2 Qd uebersprungen, 0xF7FF) plus
neun GPIO-LEDs (4,5,6, 42,41,40, 39,38,37). Shift-Bit N und GPIO-Index N schalten
synchron im gleichen Schritt; danach gemeinsamer Blink aller Ausgaenge.
Shift: DATA 11, SRCLK 12, RCLK 13.

### hardware_tests/shift_register_daisy_led_test/README.md
Verdrahtungstabelle 74HC595, Erklaerung Software-Bit zu IC1/IC2, typische Ursache
wenn IC2 nur beim Einschalten leuchtet (RCLK/OE/SRCLR nicht parallel).

### hardware_tests/shift_register_daisy_led_test/flash.ps1
PowerShell-Hilfsskript: kompiliert den Sketch mit `arduino-cli` (FQBN
`esp32:esp32:esp32s3`) und laedt ihn auf den ersten erkannten seriellen Port
hoch; optional `-Port COMx`. Pro Zeile nur einen Befehl ausfuehren (kein
Zusammenkleben mit `cd` oder Kommentarzeilen, sonst Parserfehler in PowerShell).

---

## tests/ - Unit-Test Sketches

### tests/master_logic_tests/master_logic_tests.ino
Arduino-basierter Unit-Test Sketch mit `AUnit` fuer zentrale Master-Logik.
Enthaelt erste Tests fuer:
- Modus-Transitionen im `FailsafeManager`
- Nachtmodus-Entscheidung im `ModeController`
- Cam/TOF-Fallback-Verhalten im `TrafficModel`

### tests/esp_now_dummy_cam/board_config.h
Board-Konfiguration fuer den Dummy-CAM-Sender: `NODE_ID` (0x01-0x08) und
`MASTER_MAC` (Unicast oder Broadcast 0xFF fuer ersten Bring-up).

### tests/esp_now_dummy_cam/esp_now_dummy_cam.ino
Minimaler ESP32-Sketch ohne Kamera: sendet gueltige `CamMessage` und
`HeartbeatMessage` per ESP-NOW an den Master fuer Hardware-Tests ohne
Edge Impulse.

---

## libraries/SmartTrafficShared/ - Gemeinsame Arduino Library

### libraries/SmartTrafficShared/library.properties
Arduino-Library-Metadaten, damit die Arduino IDE die Shared Library als
ESP32-kompatible Library erkennt.

### libraries/SmartTrafficShared/SmartTrafficShared.h
Umbrella-Header fuer Sketches. Bindet die gemeinsamen Protokoll-, Config-,
BaseNode- und ESP-NOW-Helferdateien ein.

### libraries/SmartTrafficShared/Protocol.h
Gemeinsame ESP-NOW Protokolldefinition. Enthaelt:
- `MsgType`, `OperatingMode`, `Phase` und `NodeStatus`
- verbindliche Node-IDs und Ableitungshelfer fuer Kreuzung/Richtung
- gepackte `CamMessage`, `TofMessage` und `HeartbeatMessage` Structs
- Groessen- und Protokollversions-Validierungshelfer

### libraries/SmartTrafficShared/Config.h
Gemeinsame Konstanten fuer Timing, Sensorik, Hardware-Pins und feste
Systemgroessen aus dem technischen Blueprint.

### libraries/SmartTrafficShared/BaseNode.h
Abstrakte Basisklasse fuer CamNode, TofNode und MasterNode. Verwaltet Node-ID,
Sequenznummern und Heartbeat-Erzeugung.

### libraries/SmartTrafficShared/BaseNode.cpp
Implementierung der BaseNode-Grundfunktionen inklusive Node-ID-Validierung,
Heartbeat-Aufbau und zyklischer Sequenznummern.

### libraries/SmartTrafficShared/EspNowHelper.h
Statische ESP-NOW Hilfsklasse fuer Initialisierung, Peer-Verwaltung,
Senden und Callback-Registrierung.

### libraries/SmartTrafficShared/EspNowHelper.cpp
Arduino-ESP32 Implementierung der ESP-NOW Hilfsfunktionen. Setzt WiFi in den
STA-Modus, verwaltet Peers und kapselt `esp_now_send`.

---

## cam_node/ - Kamera-Node Sketch

### cam_node/cam_node.ino
Arduino-Sketch Einstiegspunkt fuer einen Kamera-Node. Initialisiert Serial,
CameraDriver, Inferencer und CamNode und tickt den Node im Loop mit `millis()`.

### cam_node/board_config.h
Board-spezifische Konfiguration fuer den Kamera-Node. Enthaelt `NODE_ID`,
`MASTER_MAC` und die ESP32-S3-EYE Kamerapin-Zuordnung.

### cam_node/CamNode.h
Deklariert die CamNode-Klasse auf Basis von `SmartTraffic::BaseNode`.
Verbindet Kamera, Inferenz und ESP-NOW Versand.

### cam_node/CamNode.cpp
Implementiert den Kamera-Node Ablauf:
- Kameraaufnahme im `CAM_SEND_INTERVAL_MS`
- Inferenz ueber `Inferencer`
- Versand von `CamMessage`
- Versand von `HeartbeatMessage`

### cam_node/CameraDriver.h
Deklariert den Kamera-Treiber fuer Initialisierung, Frame-Capture,
Frame-Freigabe und PSRAM-/Init-Status.

### cam_node/CameraDriver.cpp
Implementiert die ESP32-S3-EYE Kamera-Initialisierung mit RGB565/QVGA,
PSRAM-Auswahl und einfachem Frame-Lifecycle ueber `esp_camera_fb_get`.

### cam_node/Inferencer.h
Deklariert den Inferenz-Adapter und das kompakte `InferenceResult`, das in
`CamMessage` ueberfuehrt wird.

### cam_node/Inferencer.cpp
Implementiert den Adapter fuer einen spaeteren Edge-Impulse-Export. Erwartet
optional eine Funktion `runSmartTrafficInference(camera_fb_t*, uint8_t*, uint8_t*)`;
ohne diese Hook-Funktion meldet der CamNode Inferenz als nicht bereit.

---

## tof_node/ - TOF-Sensor-Node Sketch

### tof_node/tof_node.ino
Arduino-Sketch Einstiegspunkt fuer den TOF-Node. Initialisiert Serial,
TofSensorArray und TofNode und tickt den Node im Loop mit `millis()`.

### tof_node/board_config.h
Board-spezifische TOF-Konfiguration. Enthaelt `NODE_ID`, `MASTER_MAC`,
I2C-Pins und PCA9548A-Adresse.

### tof_node/TofNode.h
Deklariert die TofNode-Klasse auf Basis von `SmartTraffic::BaseNode`.
Verbindet Sensorarray, Heartbeat und ESP-NOW Versand.

### tof_node/TofNode.cpp
Implementiert den TOF-Node Ablauf:
- Sensorarray im `TOF_SEND_INTERVAL_MS` auslesen
- `TofMessage` mit Presence-Bitmap, Distanzen und Sensor-Health senden
- `HeartbeatMessage` senden

### tof_node/TofSensorArray.h
Deklariert das Sensorarray mit `TofReading`, PCA9548A-Multiplexer und acht
VL53L0X-Sensorwrappern.

### tof_node/TofSensorArray.cpp
Initialisiert I2C, PCA9548A und alle acht VL53L0X-Kanaele. Liest Distanzen,
setzt `presenceBitmap` anhand des Blueprint-Schwellwerts und pflegt
`sensorHealth`. Enthalten sind periodische Reinitialisierungsversuche fuer Mux
und ausgefallene Sensor-Kanaele.

### tof_node/Pca9548aMux.h
Deklariert den kleinen PCA9548A-Multiplexer-Wrapper fuer Start und Kanalwahl.

### tof_node/Pca9548aMux.cpp
Implementiert die I2C-Kommandos fuer PCA9548A-Erkennung und Kanalaktivierung.

### tof_node/Vl53l0xSensor.h
Deklariert den Wrapper um die Adafruit-VL53L0X-Library fuer Initialisierung,
Distanzmessung und Health-Status.

### tof_node/Vl53l0xSensor.cpp
Implementiert VL53L0X-Start und Distanzmessung. Ungueltige Messwerte werden als
`TOF_NO_READING_MM` in das gemeinsame Protokoll ueberfuehrt.

---

## master/ - Master-Controller Sketch

### master/master.ino
Arduino-Sketch Einstiegspunkt fuer den Master. Initialisiert `MasterNode` und
tickt die zentrale Steuerung mit dem Blueprint-Zielzyklus. Gibt nach `begin()`
die STA-MAC und den WiFi-Kanal auf der Seriellinie aus (`[bring-up]`), damit
Sender-Boards `MASTER_MAC` setzen koennen.

### master/board_config.h
Board-Konfiguration fuer den Master. Bindet `NODE_ID`, Shift-Register-Pins und
Fussgaenger-Taster-Pins aus der Shared Config an den Sketch. Optional
`SMART_TRAFFIC_HW_TEST_LOG` (Standard 1): throttled Serial-Zeilen fuer empfangene
Cam-Daten beim Hardware-Bring-up; auf 0 setzen fuer ruhigen Seriallog im Betrieb.

### master/TrafficTypes.h
Gemeinsame Master-Typen fuer Achsen, Phasenentscheidungen,
Kreuzungsausgaben und Fussgaengergruppen-Zuordnung.

### master/MasterNode.h
Deklariert den zentralen MasterNode auf Basis von `SmartTraffic::BaseNode`.
Verbindet Empfang, EventBus, Verkehrsmodell, ModeController, State Machines,
Taster, Fussgaengerverwaltung und LED-Ausgabe.

### master/MasterNode.cpp
Implementiert den Master-Zyklus:
- ESP-NOW Queue verarbeiten
- Failsafe-/Timeout-Status aktualisieren
- Taster und Fussgaengeranforderungen verarbeiten
- Kreuzungsphasen fortschalten
- Shift-Register-Ausgabe aktualisieren
- Timing-Telemetrie fuer `rx`, `strategy`, `io` und Gesamtloop ausgeben

### master/DataReceiver.h
Deklariert den ESP-NOW Empfangspfad mit kleiner Ring-Queue, Paketvalidierung
und Sequenznummern-Pruefung.

### master/DataReceiver.cpp
Implementiert den ESP-NOW Receive-Callback, Queue-Verarbeitung und Dispatch von
`CamMessage`, `TofMessage` und `HeartbeatMessage` an den SensorEventBus.

### master/SensorEventBus.h
Deklariert den einfachen Observer-Verteiler fuer Sensor- und Heartbeat-Events.

### master/SensorEventBus.cpp
Leitet gueltige Empfangsereignisse an `TrafficModel` und `FailsafeManager`
weiter. Optional throttled `[hw-test]`-Ausgaben fuer empfangene Cam-Daten,
gesteuert ueber `SMART_TRAFFIC_HW_TEST_LOG` in `master/board_config.h`.

### master/TrafficModel.h
Deklariert das Verkehrsmodell mit Kamera- und TOF-Zustand pro Haltelinie.

### master/TrafficModel.cpp
Implementiert Cam-TOF-Fusion nach Blueprint-Prinzip: Kamera zaehlt Fahrzeuge
bei ausreichender Konfidenz, TOF liefert konservative Praesenz als Fallback.

### master/FailsafeManager.h
Deklariert Timeout-Tracking fuer acht Kamera-Nodes und den TOF-Node sowie den
aktuellen Betriebsmodus.

### master/FailsafeManager.cpp
Implementiert Statusstufen `Unknown`, `Ok`, `Warn`, `Degraded`, `Failed` und
leitet daraus `Init`, `Normal`, `Night`, `Degraded`, `TimerFallback` oder
`Failsafe` ab. Recovery auf `Ok` erfolgt erst nach mehreren gueltigen Paketen.

### master/ModeController.h
Deklariert die Entscheidungslogik fuer adaptive Gruenzeiten und bevorzugte
Fahrtrichtung pro Kreuzung.

### master/ModeController.cpp
Implementiert die erste Strategy-nahe Entscheidungslogik mit Nachfragevergleich,
Fussgaenger-Erzwingung, Nachtmodus-Entscheidung und Timer-Fallback.

### master/IntersectionController.h
Deklariert die Phasen-State-Machine pro Kreuzung inklusive Fussgaenger-Service.

### master/IntersectionController.cpp
Implementiert `GREEN_NS`, `YELLOW_NS`, `ALL_RED`, `PED_PRESTART`, `GREEN_EW`
und `YELLOW_EW` mit Mindestzeiten, Raeumzeit und Fussgaenger-Mindestgruen.

### master/LedController.h
Deklariert die Shift-Register-Ansteuerung fuer Fahrzeug- und
Fussgaenger-Ampeln.

### master/LedController.cpp
Setzt Kreuzungsphasen auf die 24 Shift-Register-Bits aus dem GPIO-Plan um und
schreibt nur bei geaendertem Bitmuster.

### master/ButtonReader.h
Deklariert entprelltes Lesen der vier Fussgaenger-Tastergruppen.

### master/ButtonReader.cpp
Implementiert INPUT_PULLUP-Tasterlogik mit `DEBOUNCE_TIME_MS` und
Press-Events pro Gruppe.

### master/PedestrianManager.h
Deklariert Speicherung und Auswertung von Fussgaengeranforderungen.

### master/PedestrianManager.cpp
Implementiert Anforderungsaufnahme, Max-Wartezeit-Erkennung und Loeschen
bedienter Fussgaengergruppen.

---

## dataset_creation/ - Datenerfassung und Upload

### dataset_creation/edge_impulse_uploader.py
Python-CLI fuer Edge-Impulse-Uploads mit zwei Modi:
- `files`: Upload lokaler Bilder oder Verzeichnisse
- `camera`: Direkter Stream vom ESP32 CameraWebServer Endpoint `/capture`
  ohne Zwischenspeicherung auf der Festplatte
- `listen-button`: Hintergrund-Listener, pollt `/capture_event` und uploaded
  automatisch bei neuem Capture-Button-Event in der ESP-Webapp
- Unterstuetzt Label, Metadata JSON, Duplicate-Schutz und Dry-Run

### dataset_creation/README.md
Kompakte Quick-Start Anleitung fuer den operativen Datensatz-Workflow:
- WiFi: `wifi_secrets.h` aus Vorlage (Hotspot, z. B. iPhone)
- Endpunkt-Checks (`/capture`, `/capture_event`)
- Direkt-Upload (`camera` Modus)
- Listener-Betrieb fuer Webapp-Still-Button (`listen-button`)
- Upload lokaler Bilder (`files`)
- empfohlene Retry/Timeout-Parameter
- Troubleshooting der haeufigsten Fehler

### dataset_creation/main/main.ino
Einstieg des ESP32 CameraWebServer-Sketches. Laedt nur noch `wifi_secrets.h`
fuer SSID/Passwort (keine Klartext-Credentials im Repository).

### dataset_creation/main/wifi_secrets.h.example
Vorlage fuer `WIFI_SSID` / `WIFI_PASSWORD`. Nach `wifi_secrets.h` kopieren;
`wifi_secrets.h` ist gitignored.

### dataset_creation/main/board_config.h
Kamera-Modell und Board-Pins fuer den Webserver-Sketch.

### dataset_creation/main/camera_pins.h / camera_index.h
Pin- und Modelldefinitionen fuer die Kamera-Initialisierung.

### dataset_creation/main/app_httpd.cpp
HTTP-Server inkl. `/capture`, `/capture_event` und Loop-Schutz fuer den
Listener-Upload.

### dataset_creation/main/partitions.csv
Partitionsschema fuer den CameraWebServer-Build.


## docs/ - Alle Planungs- und Architektur-Dokumente

### docs/GPIO_PLAN.md
Hardware-Verdrahtungsplan. Enthaelt:
- Parallelschaltungs-Prinzip (20 Ausgaenge statt 56)
- 74HC595 Shift-Register Bit-Zuordnung
- Taster GPIO-Zuordnung (4 Pins mit Pull-up)
- TOF-Slave Verdrahtung (PCA9548A bevorzugt, XSHUT alternativ)
- Schaltschema und Strom-Berechnung
- Vollstaendige Stueckliste

### docs/UML_CLASS_DIAGRAMS.md
Aktualisierte UML-Zielstruktur auf Basis des Blueprints. Enthaelt:
- Shared Protocol (Cam/TOF/Heartbeat Nachrichten)
- BaseNode-Template fuer CamNode, TofNode und MasterNode
- Strategy-, State- und Observer-Pattern im Master
- TOF-Subsystem mit PCA9548A-Multiplexer
- I/O und Fussgaengerlogik (LedController, ButtonReader, PedestrianManager)
- zentrale Enums (OperatingMode, Phase, NodeId)

### docs/DATASET_CREATION_IMPLEMENTATION.md
Technische Implementierungsdoku fuer den Datenerfassungs- und Upload-Workflow.
Enthaelt:
- konkrete Code-Aenderungen in Python und ESP-Firmware
- Listener-Architektur (`/capture_event` + Loop-Schutz)
- CLI-Befehle fuer `files`, `camera`, `listen-button`
- Retry/Timeout/Backoff-Strategie
- Troubleshooting und Betriebsparameter

### docs/BLUEPRINT_TECHNICAL.md
Verbindliche technische Spezifikation fuer die Implementierung. Enthaelt:
- Abweichungen gegenueber frueheren Plaenen (Arduino IDE statt PlatformIO, PCA9548A)
- Node-ID Schema (0x01-0x08 Cam, 0x10 TOF, 0xF0 Master)
- ESP-NOW Nachrichtenformate (CamMessage, TofMessage, Heartbeat) inkl. `protocolVersion`, `sequenceNumber`, `statusFlags`
- Timeout-/Schwellwerte-Tabelle (Kommunikation, Ampelphasen, Sensorik)
- Timeout-Logik auf Master-Empfangszeit (`lastRxMs`) statt Senderzeit
- Master State Machine (Modus-Transitionen und Intersection-Phasen)
- Safety-Policy (5 Regeln, Cam-TOF-Validierungsmatrix)
- Arduino IDE Projektstruktur (.ino Sketches + Shared Library)
- Adaptive Steuerungslogik (Gruenzeitberechnung, Gruene Welle)
- Verbindliche Timing-Optimierungsstrategie (direkter Registerzugriff, Hot-Path-Optimierung)
- Dual-Core-Zielbild Master/TOF (Core-Trennung Funk vs. Logik/Sensorik); Cam abhaengig von Edge-Impulse-Export
- Restrisiken und Gegenmassnahmen fuer Funklast, Dual-Core, Build-Setup und Timing-Wartbarkeit
- Datenfluss pro Master-Zyklus (10 Schritte, Zielzeit <10ms)
- Implementierungsreihenfolge (5 Phasen)

### docs/DOC_GATE_CHECK.md
Kompakte Qualitaets-Checkliste fuer Doku-Konsistenz vor Coding/Merge. Enthaelt:
- Source-of-Truth-Regeln (Blueprint/UML/GPIO)
- Duplication- und Widerspruchs-Checks
- Safety- und Timing-Konsistenzkriterien
- kurzen 4-Schritte-Prozess zur Freigabe der Dokumentation

### docs/INTEGRATION_TEST_PLAN.md
Integrations- und Testplan fuer den aktuellen Implementierungsstand. Enthaelt:
- Toolchain-Voraussetzungen fuer Arduino IDE/CLI
- empfohlene Compile-Kommandos fuer `cam_node`, `tof_node` und `master`
- Board-Konfiguration vor dem Flashen
- Bring-up Reihenfolge
- Safety-Szenarien und Messpunkte
- aktuellen Build-Stand und Timing-Telemetrie-Hinweise

### docs/HARDWARE_LAB_TEST_PLAN.md
Labor-orientierter Schritt-fuer-Schritt-Testplan fuer die Hardware-Bank.
Enthaelt:
- Phasen 0–5 (Vorbereitung, Master allein, Dummy-Cam ueber ESP-NOW, TOF,
  Mehr-Sender-Last, echte Cam nach Edge Impulse)
- klare Rollenaufteilung **Coding Agent** vs **Monteur/Flasher**
- Pass/Fail-Kriterien und Verweis auf `INTEGRATION_TEST_PLAN.md` fuer Compile
