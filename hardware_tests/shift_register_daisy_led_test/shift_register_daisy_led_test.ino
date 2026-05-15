/**
 * Daisy-chained 74HC595 (16 outputs) plus nine direct GPIO LEDs (green/yellow/red x3).
 * IC2 Qd (software bit 11) is skipped (damaged output).
 * Shift: DATA=11, SRCLK=12, RCLK=13.
 * GPIO LEDs: 4,5,6 then 42,41,40 then 39,38,37 (each triplet green,yellow,red).
 */
#include <Arduino.h>

namespace {

constexpr uint8_t kDataPin = 11;
constexpr uint8_t kClockPin = 12;
constexpr uint8_t kLatchPin = 13;
constexpr uint8_t kShiftOutputCount = 16;
constexpr uint8_t kSkippedShiftBit = 11;

constexpr uint16_t kAllShiftOutputs = 0xF7FFU;

constexpr uint8_t kGpioLedCount = 9;
constexpr uint8_t kGpioLedPins[kGpioLedCount] = {4, 5, 6, 42, 41, 40, 39, 38, 37};

constexpr uint32_t kStepHoldMs = 350;
constexpr uint32_t kAllBlinkOnMs = 500;
constexpr uint32_t kAllBlinkOffMs = 500;
constexpr uint32_t kCyclePauseMs = 300;

bool shouldSkipShiftBit(uint8_t bit) {
    return bit == kSkippedShiftBit;
}

void writeShiftRegister(uint16_t pattern) {
    digitalWrite(kLatchPin, LOW);
    for (int8_t bitIndex = static_cast<int8_t>(kShiftOutputCount - 1); bitIndex >= 0; bitIndex--) {
        digitalWrite(kClockPin, LOW);
        digitalWrite(kDataPin, (pattern & (1U << bitIndex)) != 0 ? HIGH : LOW);
        digitalWrite(kClockPin, HIGH);
    }
    digitalWrite(kLatchPin, HIGH);
}

void setAllGpioLeds(bool isOn) {
    for (uint8_t index = 0; index < kGpioLedCount; index++) {
        digitalWrite(kGpioLedPins[index], isOn ? HIGH : LOW);
    }
}

void runSequentialShiftSweep() {
    for (uint8_t bit = 0; bit < kShiftOutputCount; bit++) {
        if (shouldSkipShiftBit(bit)) {
            continue;
        }
        writeShiftRegister(static_cast<uint16_t>(1U << bit));
        delay(kStepHoldMs);
    }
    writeShiftRegister(0);
    delay(100);
}

void runAllShiftOutputsBlinkOnce() {
    writeShiftRegister(kAllShiftOutputs);
    delay(kAllBlinkOnMs);
    writeShiftRegister(0);
    delay(kAllBlinkOffMs);
}

void runSequentialGpioSweep() {
    for (uint8_t index = 0; index < kGpioLedCount; index++) {
        digitalWrite(kGpioLedPins[index], HIGH);
        delay(kStepHoldMs);
        digitalWrite(kGpioLedPins[index], LOW);
    }
    delay(100);
}

void runAllGpioLedsBlinkOnce() {
    setAllGpioLeds(true);
    delay(kAllBlinkOnMs);
    setAllGpioLeds(false);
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
    for (uint8_t index = 0; index < kGpioLedCount; index++) {
        pinMode(kGpioLedPins[index], OUTPUT);
        digitalWrite(kGpioLedPins[index], LOW);
    }
    writeShiftRegister(0);
}

void loop() {
    runSequentialShiftSweep();
    runAllShiftOutputsBlinkOnce();
    runSequentialGpioSweep();
    runAllGpioLedsBlinkOnce();
    delay(kCyclePauseMs);
}
