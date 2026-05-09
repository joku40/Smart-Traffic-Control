# Dataset Creation - Quick Start

Diese Anleitung zeigt die wichtigsten Befehle fuer den Datensatz-Workflow mit ESP32 CameraWebServer und Edge Impulse.

## Voraussetzungen

- ESP32-CAM mit CameraWebServer geflasht
- Erreichbare Kamera-URL (Beispiel: `http://192.168.2.86`)
- API-Key in `../.env`:
  - `EI_API_KEY=...`
- Python 3 installiert

## 1) Endpunkte pruefen

Im Browser:

- `http://192.168.2.86/capture` (liefert JPG)
- `http://192.168.2.86/capture_event` (liefert JSON mit Event-Counter)

Wenn einer der Endpunkte nicht funktioniert, zuerst ESP neu flashen.

## 2) Schnelltest Direkt-Upload

```powershell
python "dataset_creation/edge_impulse_uploader.py" camera --camera-base-url "http://192.168.2.86" --label car --category auto --count 10 --interval-ms 500 --request-timeout-sec 20 --capture-retries 4 --retry-backoff-ms 500
```

Erwartung:
- `Success > 0`
- Bilder erscheinen in Edge Impulse unter `Data acquisition`

## 3) Listener fuer Still-Button (empfohlen)

```powershell
python "dataset_creation/edge_impulse_uploader.py" listen-button --camera-base-url "http://192.168.2.86" --label car --category auto --test-ratio 0.2 --poll-ms 400 --request-timeout-sec 20 --event-retries 3 --capture-retries 4 --retry-backoff-ms 500
```

Dann im ESP-Webinterface den Still/Capture-Button klicken.

Der Listener erkennt neue Events und uploaded automatisch.

## 4) Upload lokaler Bilder

```powershell
python "dataset_creation/edge_impulse_uploader.py" files --source "C:\\captures" --recursive --label car --category auto --test-ratio 0.2
```

## Wichtige Parameter

- `--category auto`  
  Verteilt automatisch in Training/Test.
- `--test-ratio 0.2`  
  20% Testing, 80% Training.
- `--capture-retries 4`  
  Wiederholt fehlgeschlagene Captures.
- `--event-retries 3`  
  Wiederholt fehlgeschlagenes Event-Polling.

## Typische Probleme

- **Timeouts bei `/capture` oder `/capture_event`:**
  - Stream-Tab in Webapp schliessen
  - `--request-timeout-sec` erhoehen
  - Retries hochsetzen

- **Keine Bilder in Edge Impulse sichtbar:**
  - korrektes Projekt geoeffnet?
  - Training/Testing-Filter zuruecksetzen
  - Label-Filter pruefen

- **Listener laedt ohne Klick hoch:**
  - neue Firmware mit Loop-Schutz flashen
  - (`source=listener` muss aktiv sein)

