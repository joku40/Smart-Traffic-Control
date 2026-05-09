#include "TrafficModel.h"

TrafficModel::TrafficModel()
    : approaches_{} {
}

void TrafficModel::applyCameraData(const SmartTraffic::CamMessage& message, uint32_t rxMillis) {
    uint8_t approachIndex = SmartTraffic::getPresenceBit(message.nodeId);
    if (approachIndex == SmartTraffic::INVALID_INDEX) {
        return;
    }
    approaches_[approachIndex].cameraCount = message.confidence >= SmartTraffic::CAM_MIN_CONFIDENCE_PERCENT
        ? message.vehicleCount
        : 0;
    approaches_[approachIndex].confidence = message.confidence;
    approaches_[approachIndex].lastCameraRxMs = rxMillis;
}

void TrafficModel::applyTofData(const SmartTraffic::TofMessage& message, uint32_t rxMillis) {
    for (uint8_t index = 0; index < SmartTraffic::VEHICLE_APPROACH_COUNT; index++) {
        approaches_[index].tofPresent = ((message.presenceBitmap >> index) & 0x01) != 0;
        approaches_[index].lastTofRxMs = rxMillis;
    }
}

uint8_t TrafficModel::getDemand(uint8_t intersectionIndex, DirectionAxis axis, uint32_t nowMs) const {
    uint8_t baseIndex = static_cast<uint8_t>(intersectionIndex * SmartTraffic::DIRECTIONS_PER_INTERSECTION);
    uint8_t firstOffset = axis == DirectionAxis::NorthSouth ? 0 : 1;
    uint8_t secondOffset = axis == DirectionAxis::NorthSouth ? 2 : 3;
    return static_cast<uint8_t>(
        getApproachDemand(static_cast<uint8_t>(baseIndex + firstOffset), nowMs)
        + getApproachDemand(static_cast<uint8_t>(baseIndex + secondOffset), nowMs));
}

uint16_t TrafficModel::getTotalDemand(uint32_t nowMs) const {
    uint16_t totalDemand = 0;
    for (uint8_t approachIndex = 0; approachIndex < SmartTraffic::VEHICLE_APPROACH_COUNT; approachIndex++) {
        totalDemand = static_cast<uint16_t>(totalDemand + getApproachDemand(approachIndex, nowMs));
    }
    return totalDemand;
}

bool TrafficModel::hasRecentTrafficActivity(uint32_t nowMs, uint32_t activityWindowMs) const {
    for (uint8_t approachIndex = 0; approachIndex < SmartTraffic::VEHICLE_APPROACH_COUNT; approachIndex++) {
        const ApproachState& approach = approaches_[approachIndex];
        bool hasCameraActivity = approach.cameraCount > 0
            && approach.lastCameraRxMs != 0
            && nowMs - approach.lastCameraRxMs <= activityWindowMs;
        bool hasTofActivity = approach.tofPresent
            && approach.lastTofRxMs != 0
            && nowMs - approach.lastTofRxMs <= activityWindowMs;
        if (hasCameraActivity || hasTofActivity) {
            return true;
        }
    }
    return false;
}

bool TrafficModel::hasVehiclePresence(uint8_t approachIndex, uint32_t nowMs) const {
    if (approachIndex >= SmartTraffic::VEHICLE_APPROACH_COUNT) {
        return false;
    }
    return getApproachDemand(approachIndex, nowMs) > 0;
}

bool TrafficModel::isCameraFresh(const ApproachState& approach, uint32_t nowMs) const {
    return approach.lastCameraRxMs != 0 && nowMs - approach.lastCameraRxMs <= SmartTraffic::NODE_TIMEOUT_DEGRADE_MS;
}

bool TrafficModel::isTofFresh(const ApproachState& approach, uint32_t nowMs) const {
    return approach.lastTofRxMs != 0 && nowMs - approach.lastTofRxMs <= SmartTraffic::NODE_TIMEOUT_DEGRADE_MS;
}

uint8_t TrafficModel::getApproachDemand(uint8_t approachIndex, uint32_t nowMs) const {
    if (approachIndex >= SmartTraffic::VEHICLE_APPROACH_COUNT) {
        return 0;
    }
    const ApproachState& approach = approaches_[approachIndex];
    bool hasCamera = isCameraFresh(approach, nowMs) && approach.cameraCount > 0;
    bool hasTof = isTofFresh(approach, nowMs) && approach.tofPresent;
    if (hasCamera) {
        return approach.cameraCount;
    }
    return hasTof ? 1 : 0;
}
