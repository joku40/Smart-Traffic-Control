#include "ButtonReader.h"

#include "board_config.h"

#include <Arduino.h>

ButtonReader::ButtonReader()
    : pins_{MASTER_BUTTON_A_NS_PIN, MASTER_BUTTON_A_EW_PIN, MASTER_BUTTON_B_NS_PIN, MASTER_BUTTON_B_EW_PIN},
      stableState_{true, true, true, true},
      lastReadState_{true, true, true, true},
      pendingPress_{false, false, false, false},
      lastChangeMs_{} {
}

void ButtonReader::begin() {
    for (uint8_t index = 0; index < SmartTraffic::PEDESTRIAN_GROUP_COUNT; index++) {
        pinMode(pins_[index], INPUT_PULLUP);
    }
}

void ButtonReader::update(uint32_t nowMs) {
    for (uint8_t index = 0; index < SmartTraffic::PEDESTRIAN_GROUP_COUNT; index++) {
        bool readState = digitalRead(pins_[index]) == HIGH;
        if (readState != lastReadState_[index]) {
            lastReadState_[index] = readState;
            lastChangeMs_[index] = nowMs;
        }
        if (nowMs - lastChangeMs_[index] < SmartTraffic::DEBOUNCE_TIME_MS) {
            continue;
        }
        if (readState == stableState_[index]) {
            continue;
        }
        stableState_[index] = readState;
        if (!stableState_[index]) {
            pendingPress_[index] = true;
        }
    }
}

bool ButtonReader::consumePress(uint8_t groupIndex) {
    if (groupIndex >= SmartTraffic::PEDESTRIAN_GROUP_COUNT || !pendingPress_[groupIndex]) {
        return false;
    }
    pendingPress_[groupIndex] = false;
    return true;
}
