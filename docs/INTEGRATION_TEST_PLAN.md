# Integration & Test Plan - Smart Traffic Control

Fuer einen **labororientierten Ablauf mit Rollen Coding Agent vs. Monteur**
siehe `docs/HARDWARE_LAB_TEST_PLAN.md` (inkl. **Erster Flash** mit
`tests/esp_now_dummy_cam` und `[bring-up]` / `[hw-test]` Serienzeilen am Master).

Ziel: Den aktuellen Stand der drei Arduino-Sketches reproduzierbar bauen,
auf Hardware bringen und gegen die Safety-Anforderungen aus dem Blueprint
testen.

## 1. Toolchain-Voraussetzungen

- Arduino IDE oder Arduino CLI installieren.
- ESP32 Board-Paket installieren.
- Adafruit VL53L0X Library installieren.
- `libraries/SmartTrafficShared/` in den Arduino-Libraries-Pfad kopieren,
  verlinken oder bei Arduino CLI per `--libraries libraries` einbinden.
- Fuer ESP32-S3 Builds ein passendes Board/FQBN auswaehlen, z. B.
  `esp32:esp32:esp32s3`, falls lokal vorhanden.

## 2. Compile-Checks

Empfohlene Arduino-CLI Befehle aus dem Repository-Root:

```powershell
powershell -ExecutionPolicy Bypass -File "scripts/compile_sketches.ps1"
```

Oder einzeln:

```powershell
arduino-cli compile --fqbn esp32:esp32:esp32s3 --libraries libraries cam_node
arduino-cli compile --fqbn esp32:esp32:esp32s3 --libraries libraries tof_node
arduino-cli compile --fqbn esp32:esp32:esp32s3 --libraries libraries master
arduino-cli compile --fqbn esp32:esp32:esp32s3 --libraries libraries tests/esp_now_dummy_cam
```

Wenn `arduino-cli` nicht auf dem PATH liegt, nutzt
`scripts/compile_sketches.ps1` automatisch die in der Arduino IDE gebuendelte
CLI (`resources/app/lib/backend/resources/arduino-cli.exe`), sofern vorhanden.

## 3. Board-Konfiguration vor Flash

- `cam_node/board_config.h`
  - `NODE_ID` auf `0x01` bis `0x08` setzen.
  - `MASTER_MAC` durch die echte Master-MAC ersetzen, sobald bekannt.
- `tof_node/board_config.h`
  - `NODE_ID` bleibt `0x10`.
  - `MASTER_MAC` durch die echte Master-MAC ersetzen, sobald bekannt.
- `master/board_config.h`
  - Shift-Register- und Taster-Pins gegen reale Verdrahtung pruefen.

## 4. Bring-up Reihenfolge

1. Master flashen und serielle Ausgabe pruefen.
2. TOF-Node flashen und I2C/Mux/Sensor-Health pruefen.
3. Einen CamNode flashen und ESP-NOW Empfang am Master pruefen.
4. Restliche CamNodes einzeln hinzufuegen.
5. Erst nach stabiler Einzelkommunikation alle Nodes parallel betreiben.

## 5. Safety-Szenarien

- Keine Nodes aktiv:
  - Master darf keine konfliktierenden Gruenphasen ausgeben.
  - Nach Timeout muss Timer-Fallback aktiv werden.
- Nur TOF aktiv:
  - Master darf DEGRADED/TOF-orientiert weiterlaufen.
- Mehr als drei CamNodes aus:
  - Master muss in DEGRADED wechseln.
- TOF-Node aus:
  - Master muss in TIMER_FALLBACK wechseln.
- Fussgaenger-Taster gedrueckt:
  - Anforderung muss gehalten werden.
  - Nach `PED_MAX_WAIT_MS` muss Service erzwungen werden.
  - `PED_MIN_GREEN_MS` darf nicht unterschritten werden.
- Phasenwechsel:
  - `YELLOW_TIME_MS` und `ALL_RED_CLEARANCE_MS` duerfen nicht verkuerzt werden.
  - Es duerfen nie Nord/Sued und Ost/West gleichzeitig Fahrzeug-Gruen haben.

## 6. Messpunkte

- Master-Loop-Zeit gegen `MASTER_LOOP_TARGET_MS` pruefen.
- Empfangsalter pro Node gegen `NODE_TIMEOUT_*` pruefen.
- ESP-NOW Paketverlust bei allen neun Sendern beobachten.
- Shift-Register-Ausgabe mit GPIO-Plan abgleichen.

## 7. Aktueller lokaler Stand

- Sketches `cam_node`, `tof_node`, `master` und `tests/esp_now_dummy_cam` kompilieren
  lokal mit ESP32-Core `3.3.8` (siehe `scripts/compile_sketches.ps1`).
- Build-Umgebung mit `Adafruit_VL53L0X` inklusive Abhaengigkeiten getestet.
- Master: zyklische Timing-Metriken (`rx`, `strategy`, `io`, Gesamtloop) auf Serial;
  Bring-up-Zeilen `[bring-up]` / optional `[hw-test]` siehe `docs/HARDWARE_LAB_TEST_PLAN.md`.
