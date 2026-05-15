/**
 * Daisy-chained 74HC595 (2 x 8 bits = 16 outputs).
 * Loop: each output Qa..Qh on IC1 then IC2 in turn, then all 16 blink once.
 * IC1: software bits 0-7 (Qa=0 .. Qh=7). IC2: bits 8-15 (Qa=8 .. Qh=15).
 * Pins: DATA=11, SRCLK=12, RCLK=13 (ESP32-S3 master).
 */
#include <Arduino.h>

namespace {

constexpr uint8_t kDataPin = 11;
constexpr uint8_t kClockPin = 12;
constexpr uint8_t kLatchPin = 13;
constexpr uint8_t kOutputCount = 16;

constexpr uint16_t kAllOutputs = 0xFFFFU;

constexpr uint32_t kStepHoldMs = 350;
constexpr uint32_t kAllBlinkOnMs = 500;
constexpr uint32_t kAllBlinkOffMs = 500;
constexpr uint32_t kCyclePauseMs = 300;

void writeShiftRegister(uint16_t pattern) {
    digitalWrite(kLatchPin, LOW);
    for (int8_t bitIndex = static_cast<int8_t>(kOutputCount - 1); bitIndex >= 0; bitIndex--) {
        digitalWrite(kClockPin, LOW);
        digitalWrite(kDataPin, (pattern & (1U << bitIndex)) != 0 ? HIGH : LOW);
        digitalWrite(kClockPin, HIGH);
    }
    digitalWrite(kLatchPin, HIGH);
}

void runSequentialOutputSweep() {
    for (uint8_t bit = 0; bit < kOutputCount; bit++) {
        writeShiftRegister(static_cast<uint16_t>(1U << bit));
        delay(kStepHoldMs);
    }
    writeShiftRegister(0);
    delay(100);
}

void runAllOutputsBlinkOnce() {
    writeShiftRegister(kAllOutputs);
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
    runSequentialOutputSweep();
    runAllOutputsBlinkOnce();
    delay(kCyclePauseMs);
}
