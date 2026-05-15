/**
 * Daisy-chained 74HC595 (2 x 8 bits). Six LEDs: IC1/IC2 each Qa,Qb,Qc (green,yellow,red).
 * Loop: each LED on in turn, then all six blink once together.
 * Pins: DATA=11, SRCLK=12, RCLK=13 (ESP32-S3 master).
 */
#include <Arduino.h>

namespace {

constexpr uint8_t kDataPin = 11;
constexpr uint8_t kClockPin = 12;
constexpr uint8_t kLatchPin = 13;
constexpr uint8_t kChainBitCount = 16;

constexpr uint16_t kAllSixLeds = 0x0707U;

constexpr uint8_t kLedCount = 6;
constexpr uint16_t kLedPatterns[kLedCount] = {
    0x0001U,  // IC1 Qa green
    0x0002U,  // IC1 Qb yellow
    0x0004U,  // IC1 Qc red
    0x0100U,  // IC2 Qa green
    0x0200U,  // IC2 Qb yellow
    0x0400U,  // IC2 Qc red
};

constexpr uint32_t kStepHoldMs = 400;
constexpr uint32_t kAllBlinkOnMs = 500;
constexpr uint32_t kAllBlinkOffMs = 500;
constexpr uint32_t kCyclePauseMs = 300;

void writeShiftRegister(uint16_t pattern) {
    digitalWrite(kLatchPin, LOW);
    for (int8_t bitIndex = static_cast<int8_t>(kChainBitCount - 1); bitIndex >= 0; bitIndex--) {
        digitalWrite(kClockPin, LOW);
        digitalWrite(kDataPin, (pattern & (1U << bitIndex)) != 0 ? HIGH : LOW);
        digitalWrite(kClockPin, HIGH);
    }
    digitalWrite(kLatchPin, HIGH);
}

void runSequentialLedSweep() {
    for (uint8_t index = 0; index < kLedCount; index++) {
        writeShiftRegister(kLedPatterns[index]);
        delay(kStepHoldMs);
    }
    writeShiftRegister(0);
    delay(100);
}

void runAllLedsBlinkOnce() {
    writeShiftRegister(kAllSixLeds);
    delay(kAllBlinkOnMs);
    writeShiftRegister(0);
    delay(kAllBlinkOffMs);
}

}  // namespace

void setup() {
    pinMode(kDataPin, OUTPUT);
    pinMode(kClockPin, OUTPUT);
    pinMode(kLatchPin, OUTPUT);
    digitalWrite(kDataPin, LOW);
    digitalWrite(kClockPin, LOW);
    digitalWrite(kLatchPin, LOW);
    writeShiftRegister(0);
}

void loop() {
    runSequentialLedSweep();
    runAllLedsBlinkOnce();
    delay(kCyclePauseMs);
}
