# Dataset Creation - Implementierungsdokumentation

Dieses Dokument beschreibt die konkret umgesetzte Loesung fuer die Datensatzerstellung mit ESP32 CameraWebServer und Edge Impulse.

## 1) Ziel der Implementierung

- Bilder vom ESP32 (CameraWebServer, z. B. ESP32-S3-EYE) in Edge Impulse hochladen
- Zwei Aufnahmewege:
  - direkt aus lokal gespeicherten Bildern
  - live von der Kamera ohne Zwischenspeichern
- Automatische Reaktion auf Capture-Button-Events aus der ESP-Webapp
- Robustes Verhalten bei instabilem WLAN (Timeouts, Retries, Backoff)
- Automatische Verteilung in Training/Test mit `category=auto`

## 2) Geaenderte Dateien

### Python

- `dataset_creation/edge_impulse_uploader.py`
  - stark erweitert und in produktionsfaehigen CLI-Workflow ueberfuehrt

### ESP Firmware

- `dataset_creation/main/main.ino`
  - WiFi-Zugangsdaten nur ueber `wifi_secrets.h` (lokal, gitignored; Vorlage `wifi_secrets.h.example`). Ueblicher Feldworkflow: Handy-Hotspot (z. B. iPhone *Persoenlicher Hotspot*), Kamera-URL aus Serial-Log (`http://<ESP_IP>`).
- `dataset_creation/main/app_httpd.cpp`
  - Event-Counter fuer Capture-Events eingebaut
  - neuen Endpoint `/capture_event` registriert
  - Loop-Schutz eingebaut (`source=listener`)

### Konfiguration

- `.env`
  - API-Key zentral als `EI_API_KEY`
  - wird vom Python-Skript automatisch geladen

### Dokumentation

- `FILE_DOCUMENTATION.md`
  - um neue Dateien/Funktionen erweitert

## 3) Python-Skript: Funktionen

Das Skript `dataset_creation/edge_impulse_uploader.py` unterstuetzt folgende Modi:

- `files`
  - Upload lokaler Dateien/Ordner (`.jpg/.jpeg/.png`)
- `camera`
  - direkter Abruf von `GET /capture` und Upload zu Edge Impulse
- `listen-button`
  - pollt `GET /capture_event` und uploaded automatisch, sobald neue Button-Events erkannt werden

## 4) Wichtige Features im Skript

- `.env`-Support
  - API-Key wird automatisch aus `EI_API_KEY` geladen
  - `--api-key` ist optional
- Response-Validierung
  - nicht nur Top-Level `success`, sondern auch `files[].success` wird geprueft
- Metadata-Validierung
  - Metadata-Werte werden als Strings gesendet (Edge Impulse Anforderung)
- Auto-Split
  - `--category auto` mit:
    - `--test-ratio` (default 0.2)
    - `--split-seed` (reproduzierbar)
- Zuverlaessigkeit
  - `--capture-retries`
  - `--event-retries`
  - `--retry-backoff-ms`
  - `--request-timeout-sec`

## 5) ESP-Webserver Erweiterung

In `dataset_creation/main/app_httpd.cpp` wurde implementiert:

- globaler Event-Counter:
  - `static volatile uint32_t s_capture_events`
- neuer Endpoint:
  - `GET /capture_event` -> `{"capture_events":N}`
- Anpassung in `capture_handler`:
  - `s_capture_events++` nur fuer echte Webapp-Captures
  - Aufrufe mit `?source=listener` erhoehen den Counter nicht

Dadurch wird ein Selbst-Trigger-Loop verhindert:

- Listener erkennt Event
- Listener macht internen Capture-Call
- interner Capture zaehlt nicht als neues Event
- kein endloses Nachtriggern

## 6) Empfohlene Betriebsbefehle

## Listener (empfohlen im Betrieb)

```powershell
python "dataset_creation/edge_impulse_uploader.py" listen-button --camera-base-url "http://<ESP_IP>" --label car --category auto --test-ratio 0.2 --poll-ms 400 --request-timeout-sec 20 --event-retries 3 --capture-retries 4 --retry-backoff-ms 500
```

## Direkter Kameratest

```powershell
python "dataset_creation/edge_impulse_uploader.py" camera --camera-base-url "http://<ESP_IP>" --label car --category auto --count 20 --interval-ms 500 --request-timeout-sec 20 --capture-retries 4 --retry-backoff-ms 500
```

## Lokale Dateien

```powershell
python "dataset_creation/edge_impulse_uploader.py" files --source "C:\\captures" --label car --category auto --test-ratio 0.2 --recursive
```

## 7) Troubleshooting (kurz)

- Wenn keine Uploads erscheinen:
  - korrektes Edge-Impulse-Projekt pruefen
  - Filter in Data Acquisition zuruecksetzen
  - Kategorie `training`/`testing` beachten
- Bei Timeout-Warnungen:
  - Stream-Ansicht im Browser schliessen
  - `--request-timeout-sec` erhoehen
  - `--capture-retries` erhoehen
- Wenn Listener nichts erkennt:
  - Firmware neu flashen
  - `http://<ESP-IP>/capture_event` im Browser pruefen

