#include "LedController.h"

#include "board_config.h"

#include <Arduino.h>

LedController::LedController()
    : bits_(0),
      lastBits_(0xFFFFFFFF),
      isDirty_(true) {
}

void LedController::begin() {
    pinMode(MASTER_SR_DATA_PIN, OUTPUT);
    pinMode(MASTER_SR_CLOCK_PIN, OUTPUT);
    pinMode(MASTER_SR_LATCH_PIN, OUTPUT);
    digitalWrite(MASTER_SR_DATA_PIN, LOW);
    digitalWrite(MASTER_SR_CLOCK_PIN, LOW);
    digitalWrite(MASTER_SR_LATCH_PIN, LOW);
    flush();
}

void LedController::applyOutputs(const IntersectionOutput outputs[SmartTraffic::INTERSECTION_COUNT]) {
    bits_ = 0;
    for (uint8_t intersectionIndex = 0; intersectionIndex < SmartTraffic::INTERSECTION_COUNT; intersectionIndex++) {
        setIntersectionVehicleBits(intersectionIndex, outputs[intersectionIndex]);
    }
    setBit(16, !outputs[0].isPedestrianNsGreen);
    setBit(17, outputs[0].isPedestrianNsGreen);
    setBit(18, !outputs[0].isPedestrianEwGreen);
    setBit(19, outputs[0].isPedestrianEwGreen);
    setBit(20, !outputs[1].isPedestrianNsGreen);
    setBit(21, outputs[1].isPedestrianNsGreen);
    setBit(22, !outputs[1].isPedestrianEwGreen);
    setBit(23, outputs[1].isPedestrianEwGreen);
    isDirty_ = bits_ != lastBits_;
}

void LedController::setFailsafeBlink(bool isOn) {
    bits_ = 0;
    if (isOn) {
        setBit(1, true);
        setBit(4, true);
        setBit(9, true);
        setBit(12, true);
    }
    isDirty_ = bits_ != lastBits_;
}

void LedController::flush() {
    if (!isDirty_) {
        return;
    }
    writeRegisterValue();
    lastBits_ = bits_;
    isDirty_ = false;
}

void LedController::setIntersectionVehicleBits(uint8_t intersectionIndex, const IntersectionOutput& output) {
    uint8_t baseBit = static_cast<uint8_t>(intersectionIndex * 8);
    bool isNsGreen = output.phase == SmartTraffic::Phase::GreenNs;
    bool isEwGreen = output.phase == SmartTraffic::Phase::GreenEw;
    bool isNsYellow = output.phase == SmartTraffic::Phase::YellowNs;
    bool isEwYellow = output.phase == SmartTraffic::Phase::YellowEw;
    setVehicleGroup(baseBit, !isNsGreen && !isNsYellow, isNsYellow, isNsGreen);
    setVehicleGroup(static_cast<uint8_t>(baseBit + 3), !isEwGreen && !isEwYellow, isEwYellow, isEwGreen);
}

void LedController::setVehicleGroup(uint8_t baseBit, bool isRed, bool isYellow, bool isGreen) {
    setBit(baseBit, isRed);
    setBit(static_cast<uint8_t>(baseBit + 1), isYellow);
    setBit(static_cast<uint8_t>(baseBit + 2), isGreen);
}

void LedController::setBit(uint8_t bitIndex, bool isOn) {
    if (isOn) {
        bits_ |= static_cast<uint32_t>(1UL << bitIndex);
        return;
    }
    bits_ &= ~static_cast<uint32_t>(1UL << bitIndex);
}

void LedController::writeRegisterValue() {
    digitalWrite(MASTER_SR_LATCH_PIN, LOW);
    for (int8_t bitIndex = 23; bitIndex >= 0; bitIndex--) {
        digitalWrite(MASTER_SR_CLOCK_PIN, LOW);
        digitalWrite(MASTER_SR_DATA_PIN, (bits_ & (1UL << bitIndex)) != 0 ? HIGH : LOW);
        digitalWrite(MASTER_SR_CLOCK_PIN, HIGH);
    }
    digitalWrite(MASTER_SR_LATCH_PIN, HIGH);
}
