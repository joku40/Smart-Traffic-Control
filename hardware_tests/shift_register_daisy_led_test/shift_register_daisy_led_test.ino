/**
 * Daisy-chained 74HC595 shift register LED bring-up (2 x 8 outputs = 16 bits).
 *
 * Exercises six LEDs wired to register A outputs Q1-Q3 and register B outputs Q1-Q3.
 * Bit mapping matches GPIO_PLAN.md for the first two register bytes: A uses bit 0-2,
 * B uses bit 8-10 (Q1 = LSB of each group if your modules label outputs Q1..Q8).
 *
 * Shift order matches master/LedController.cpp: MSB of the 16-bit word is clocked first.
 * Pins match libraries/SmartTrafficShared/Config.h (ESP32-S3 master).
 */
#include <Arduino.h>

namespace {

constexpr uint8_t kDataPin = 11;
constexpr uint8_t kClockPin = 12;
constexpr uint8_t kLatchPin = 13;
constexpr uint8_t kChainBitCount = 16;

/** Register A: first IC in chain from MCU (GPIO plan bits 0-7). */
constexpr uint16_t kRegAQ1 = 1U << 0;
constexpr uint16_t kRegAQ2 = 1U << 1;
constexpr uint16_t kRegAQ3 = 1U << 2;
/** Register B: second IC (GPIO plan bits 8-15). */
constexpr uint16_t kRegBQ1 = 1U << 8;
constexpr uint16_t kRegBQ2 = 1U << 9;
constexpr uint16_t kRegBQ3 = 1U << 10;

constexpr uint32_t kStepHoldMs = 350;
constexpr uint32_t kChasePeriodMs = 180;

void writeShiftRegister(uint16_t pattern) {
    digitalWrite(kLatchPin, LOW);
    for (int8_t bitIndex = static_cast<int8_t>(kChainBitCount - 1); bitIndex >= 0; bitIndex--) {
        digitalWrite(kClockPin, LOW);
        digitalWrite(kDataPin, (pattern & (1U << bitIndex)) != 0 ? HIGH : LOW);
        digitalWrite(kClockPin, HIGH);
    }
    digitalWrite(kLatchPin, HIGH);
}

void runSingleLedSweep() {
    const uint16_t sequence[] = {kRegAQ1, kRegAQ2, kRegAQ3, kRegBQ1, kRegBQ2, kRegBQ3};
    for (uint16_t bits : sequence) {
        writeShiftRegister(bits);
        delay(kStepHoldMs);
    }
}

void runChaseOnSixLeds(uint32_t nowMs, uint32_t* lastStepMs, uint8_t* stepIndex) {
    const uint16_t chase[] = {kRegAQ1, kRegAQ2, kRegAQ3, kRegBQ1, kRegBQ2, kRegBQ3};
    if (nowMs - *lastStepMs < kChasePeriodMs) {
        return;
    }
    *lastStepMs = nowMs;
    *stepIndex = static_cast<uint8_t>((*stepIndex + 1) % 6);
    writeShiftRegister(chase[*stepIndex]);
}

}  // namespace

void setup() {
    Serial.begin(115200);
    pinMode(kDataPin, OUTPUT);
    pinMode(kClockPin, OUTPUT);
    pinMode(kLatchPin, OUTPUT);
    digitalWrite(kDataPin, LOW);
    digitalWrite(kClockPin, LOW);
    digitalWrite(kLatchPin, LOW);
    writeShiftRegister(0);
    Serial.println(F("shift_register_daisy_led_test: sweep A Q1-Q3 then B Q1-Q3, then chase"));
    runSingleLedSweep();
}

void loop() {
    static uint32_t lastStepMs = 0;
    static uint8_t stepIndex = 0;
    runChaseOnSixLeds(millis(), &lastStepMs, &stepIndex);
}
