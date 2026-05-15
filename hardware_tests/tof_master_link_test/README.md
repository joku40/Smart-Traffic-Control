# TOF-Slave + Master – Verdrahtung und Funk-LED-Test

## PCA9548A Multiplexer – Anschluss

Alle acht VL53L0X teilen sich **eine** I2C-Leitung am ESP32-S3 TOF-Board. Ohne MUX hätten alle Sensoren die gleiche Adresse (0x29) – der MUX schaltet jeweils **einen** Kanal durch.

```
ESP32-S3 (TOF-Node)                PCA9548A (z. B. 0x70)              VL53L0X (je Kanal)
─────────────────────              ───────────────────              ─────────────────
GPIO 8 (SDA) ───────────────────── SDA
GPIO 9 (SCL) ───────────────────── SCL
3,3 V        ───────────────────── VCC
GND          ───────────────────── GND
                                   SD0/SC0 ── SDA ── Sensor Kanal 0 (Kreuzung A, Nord)
                                   SD1/SC1 ── SDA ── Sensor Kanal 1 (A, Ost)
                                   …
                                   SD7/SC7 ── SDA ── Sensor Kanal 7 (B, West)

Pro Sensor: VL53L0X VCC, GND, SDA, SCL an den **Kanal-Pins** des MUX (nicht direkt an ESP-SDA/SCL
parallel zu allen – nur über den aktiven Kanal).
```

| MUX-Kanal | Bit im `presenceBitmap` | Haltelinie (Plan) |
|-----------|-------------------------|-------------------|
| 0 | 0 | Kreuzung A, Nord |
| 1 | 1 | A, Ost |
| 2 | 2 | A, Süd |
| 3 | 3 | A, West |
| 4 | 4 | Kreuzung B, Nord |
| 5 | 5 | B, Ost |
| 6 | 6 | B, Süd |
| 7 | 7 | B, West |

**Adresse MUX:** Standard `0x70` (`TOF_NODE_PCA9548A_ADDRESS` in `tof_node/board_config.h`).  
A0–A2 am PCA9548A bestimmen die Adresse (alle LOW → 0x70).

**Software:** `Pca9548aMux::selectChannel(n)` schreibt `1 << n` per I2C – nur Kanal `n` ist aktiv, dann spricht `Vl53l0xSensor` den Sensor auf 0x29 an.

## Dein Testkonzept (ESP-NOW → Ampel-LED)

1. **TOF-Node** (`tof_node/`) sendet alle 100 ms `TofMessage` (8 Distanzen + `presenceBitmap`).
2. **Master** (`master_tof_presence_led_test`) empfängt per ESP-NOW und schaltet **Ampel-LED n**, wenn Distanz Kanal **n** ≤ **10 mm**, sonst aus.
3. So testest du **Sensor + MUX + Funk + Master** in einem Durchgang.

| TOF-Kanal | Master-LED (Shift-Bit) | Bedeutung im Test |
|-----------|------------------------|-------------------|
| 0 | Bit 0 (IC1 Qa) | „Ampel 1“ |
| 1 | Bit 1 (IC1 Qb) | „Ampel 2“ |
| … | … | … |
| 7 | Bit 7 (IC1 Qh) | „Ampel 8“ |

**Hinweis:** Im Produktivcode ist die Schwelle `TOF_PRESENCE_THRESHOLD_MM = 50` mm (`Config.h`). Der LED-Test am Master nutzt bewusst **10 mm** aus den Rohdaten `distances[]`.

## Ablauf im Labor

1. Master flashen: `hardware_tests/master_tof_presence_led_test/flash.ps1`  
   Serial 115200: **STA-MAC** des Masters notieren.
2. In `tof_node/board_config.h` `MASTER_MAC` auf diese MAC setzen (oder Broadcast `FF:FF:…` für ersten Test).
3. TOF-Node flashen: `tof_node/tof_node.ino` (oder lokalen Serial-Test `tof_mux_serial_test`).
4. Beide Boards einschalten, MUX + Sensoren verkabelt.
5. Hand vor Sensor 0 → LED Bit 0 an; Abstand > 10 mm → LED aus.

## Nur MUX/Sensor (ohne Funk)

Sketch `hardware_tests/tof_mux_serial_test/` – druckt Distanzen und Präsenz (10 mm) auf USB-Serial.
