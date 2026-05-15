/**
 * Daisy-chained 74HC595 (2 x 8 bits). LEDs on Qa, Qb, Qc (green, yellow, red) on BOTH ICs.
 *
 * Chain (MCU -> IC1 -> IC2):
 *   SER, SRCLK, RCLK, OE*, SRCLR* must be wired to BOTH chips in parallel.
 *   IC1 QH' (pin 9) -> IC2 SER (pin 14) only between the two ICs.
 *
 * Software (MSB shifted first, 16 clocks, then RCLK) matches master/LedController:
 *   bits 0-2  -> IC1 Qa, Qb, Qc
 *   bits 8-10 -> IC2 Qa, Qb, Qc
 *
 * If IC2 only flickers at power-on then stays dark: almost always RCLK/OE/SRCLR not
 * paralleled on the second 595 (shift register updates but outputs never latch / stay off).
 *
 * 74HC595: OE* (pin 13) -> GND; SRCLR* (pin 10) -> VCC on BOTH ICs.
 * Pins: DATA=11, SRCLK=12, RCLK=13 (ESP32-S3 master).
 */
#include <Arduino.h>

namespace {

constexpr uint8_t kDataPin = 11;
constexpr uint8_t kClockPin = 12;
constexpr uint8_t kLatchPin = 13;
constexpr uint8_t kChainBitCount = 16;

/** IC1 (near MCU): Qa=green, Qb=yellow, Qc=red */
constexpr uint16_t kIc1QaQbQc = 0x0007U;
/** IC2 (downstream): Qa=green, Qb=yellow, Qc=red */
constexpr uint16_t kIc2QaQbQc = 0x0700U;

constexpr uint32_t kSerialWaitMs = 800;
constexpr uint32_t kIsolationHoldMs = 2000;

void writeShiftRegister(uint16_t pattern) {
    digitalWrite(kLatchPin, LOW);
    for (int8_t bitIndex = static_cast<int8_t>(kChainBitCount - 1); bitIndex >= 0; bitIndex--) {
        digitalWrite(kClockPin, LOW);
        digitalWrite(kDataPin, (pattern & (1U << bitIndex)) != 0 ? HIGH : LOW);
        digitalWrite(kClockPin, HIGH);
    }
    digitalWrite(kLatchPin, HIGH);
}

void holdPattern(uint16_t pattern, const char* label) {
    writeShiftRegister(pattern);
    Serial.printf("pattern 0x%04X -> %s\n", static_cast<unsigned>(pattern), label);
}

/** Proves daisy overflow: only downstream IC should light for bits 8-10. */
void runDaisyOverflowCheck() {
    Serial.println(F("--- daisy overflow check (16 SRCLK pulses, shared RCLK) ---"));
    Serial.println(F("IC1 only: expect green/yellow/red on FIRST 595"));
    holdPattern(kIc1QaQbQc, "IC1 Qa+Qb+Qc (bits 0-2)");
    delay(kIsolationHoldMs);
    Serial.println(F("IC2 only: expect green/yellow/red on SECOND 595 (needs QH' -> SER)"));
    holdPattern(kIc2QaQbQc, "IC2 Qa+Qb+Qc (bits 8-10, overflow from IC1)");
    delay(kIsolationHoldMs);
    Serial.println(F("both ICs"));
    holdPattern(static_cast<uint16_t>(kIc1QaQbQc | kIc2QaQbQc), "IC1+IC2 all six");
    delay(kIsolationHoldMs);
    writeShiftRegister(0);
    Serial.println(F("all off"));
    delay(400);
}

void runSingleOutputWalk() {
    Serial.println(F("--- walk: one software bit (map to physical Qa..Qh) ---"));
    for (uint8_t bit = 0; bit < kChainBitCount; bit++) {
        uint16_t pattern = static_cast<uint16_t>(1U << bit);
        writeShiftRegister(pattern);
        const char* ic = (bit < 8) ? "IC1" : "IC2";
        uint8_t q = static_cast<uint8_t>((bit % 8) + 1);
        Serial.printf("bit %u (0x%04X) -> %s output Q%c\n",
                      static_cast<unsigned>(bit),
                      static_cast<unsigned>(pattern),
                      ic,
                      static_cast<char>('a' + (q - 1)));
        delay(900);
    }
    writeShiftRegister(0);
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(kSerialWaitMs);
    pinMode(kDataPin, OUTPUT);
    pinMode(kClockPin, OUTPUT);
    pinMode(kLatchPin, OUTPUT);
    digitalWrite(kDataPin, LOW);
    digitalWrite(kClockPin, LOW);
    digitalWrite(kLatchPin, LOW);
    writeShiftRegister(0);
    Serial.println(F("shift_register_daisy_led_test - Serial 115200"));
    Serial.println(F("If IC2 dark after setup: parallel RCLK+SRCLK+OE*+SRCLR* on BOTH 595"));
    runDaisyOverflowCheck();
    runSingleOutputWalk();
}

void loop() {
    static uint32_t lastMs = 0;
    static bool showIc1 = true;
    uint32_t nowMs = millis();
    if (nowMs - lastMs < kIsolationHoldMs) {
        return;
    }
    lastMs = nowMs;
    showIc1 = !showIc1;
    if (showIc1) {
        holdPattern(kIc1QaQbQc, "loop IC1 only");
    } else {
        holdPattern(kIc2QaQbQc, "loop IC2 only (overflow test)");
    }
}
