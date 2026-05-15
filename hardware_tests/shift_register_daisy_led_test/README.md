# Shift-Register Daisy-Chain LED Test

## Your wiring (74HC595)

| Pin | Name | Connect |
|-----|------|---------|
| 14 | SER | IC1 from MCU GPIO 11; IC2 from IC1 **QH'** (pin 9) |
| 11 | SRCLK | **Both** ICs (GPIO 12) |
| 12 | RCLK | **Both** ICs (GPIO 13) — latch storage → outputs |
| 13 | OE* | **Both** to **GND** (outputs enabled) |
| 10 | SRCLR* | **Both** to **VCC** (not in reset) |
| 9 | QH' | IC1 only → IC2 SER |
| 15,1,2 | Qa,Qb,Qc | Your green / yellow / red LEDs |

## Does overflow IC1 → IC2 happen in software?

Yes: each `writeShiftRegister()` sends **16** pulses on SRCLK. With MSB first (same as `master/LedController.cpp`):

- Software bits **0–7** → outputs of the **first** IC (MCU side)
- Software bits **8–15** → outputs of the **second** IC (data reached it via QH' → SER)

Test patterns:

| Pattern | Meaning |
|---------|---------|
| `0x0007` | Only IC1 Qa+Qb+Qc |
| `0x0700` | Only IC2 Qa+Qb+Qc |
| `0x0707` | All six LEDs |

## IC2 only lights at power-on

Typical cause: **RCLK (pin 12) or OE* / SRCLR* only on the first IC.**

- Without **RCLK** on IC2, its output register never updates → random power-on state, then “dead”.
- Without **OE* to GND**, outputs stay high-Z after boot.
- Without **SRCLR* to VCC**, the chip stays cleared.

SRCLK must also be on both chips (otherwise IC2 never shifts).

## Behaviour

1. Shift-register outputs on in sequence (bits 0..15), **except IC2 Qd (bit 11)** — skipped (damaged pin).
2. All shift outputs on briefly (`0xF7FF`, bit 11 masked), then off.
3. Direct GPIO LEDs on in sequence: **4,5,6** then **42,41,40** then **39,38,37** (each group green, yellow, red).
4. All nine GPIO LEDs blink once together.
5. Repeat.

## Flash

```powershell
.\flash.ps1
```
