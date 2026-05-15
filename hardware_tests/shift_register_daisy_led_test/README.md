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

1. **Synchronized sweep:** shift bit *N* and GPIO LED index *N* turn on together (step 0: bit 0 + pin 4, … step 8: bit 8 + pin 37). Bit 11 skipped. Steps 9–15: shift only (no matching GPIO).
2. **Synchronized blink:** all shift outputs (`0xF7FF`) and all nine GPIO LEDs on together, then off.
3. Repeat.

## Flash

```powershell
.\flash.ps1
```
