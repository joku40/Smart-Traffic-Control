#include "PedestrianManager.h"

PedestrianManager::PedestrianManager()
    : requestActive_{false, false, false, false},
      requestStartedMs_{} {
}

void PedestrianManager::update(ButtonReader& buttonReader, uint32_t nowMs) {
    for (uint8_t groupIndex = 0; groupIndex < SmartTraffic::PEDESTRIAN_GROUP_COUNT; groupIndex++) {
        if (!buttonReader.consumePress(groupIndex) || requestActive_[groupIndex]) {
            continue;
        }
        requestActive_[groupIndex] = true;
        requestStartedMs_[groupIndex] = nowMs;
    }
}

bool PedestrianManager::hasRequest(uint8_t intersectionIndex, DirectionAxis axis) const {
    uint8_t groupIndex = getPedestrianGroupIndex(intersectionIndex, axis);
    return groupIndex < SmartTraffic::PEDESTRIAN_GROUP_COUNT && requestActive_[groupIndex];
}

bool PedestrianManager::shouldForceService(uint8_t intersectionIndex, DirectionAxis axis, uint32_t nowMs) const {
    uint8_t groupIndex = getPedestrianGroupIndex(intersectionIndex, axis);
    if (groupIndex >= SmartTraffic::PEDESTRIAN_GROUP_COUNT || !requestActive_[groupIndex]) {
        return false;
    }
    return nowMs - requestStartedMs_[groupIndex] >= SmartTraffic::PED_MAX_WAIT_MS;
}

void PedestrianManager::clearRequest(uint8_t intersectionIndex, DirectionAxis axis) {
    uint8_t groupIndex = getPedestrianGroupIndex(intersectionIndex, axis);
    if (groupIndex >= SmartTraffic::PEDESTRIAN_GROUP_COUNT) {
        return;
    }
    requestActive_[groupIndex] = false;
    requestStartedMs_[groupIndex] = 0;
}
