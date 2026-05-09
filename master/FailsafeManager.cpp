#include "FailsafeManager.h"

FailsafeManager::FailsafeManager()
    : lastRxByTrackedNode_{},
      statusByTrackedNode_{},
      consecutiveValidPackets_{},
      operatingMode_(SmartTraffic::OperatingMode::Init) {
}

void FailsafeManager::recordNodePacket(uint8_t nodeId, uint32_t rxMillis) {
    uint8_t index = getTrackedIndex(nodeId);
    if (index == SmartTraffic::INVALID_INDEX) {
        return;
    }
    lastRxByTrackedNode_[index] = rxMillis;
    if (consecutiveValidPackets_[index] < REQUIRED_RECOVERY_PACKETS) {
        consecutiveValidPackets_[index]++;
    }
    statusByTrackedNode_[index] = consecutiveValidPackets_[index] >= REQUIRED_RECOVERY_PACKETS
        ? SmartTraffic::NodeStatus::Ok
        : SmartTraffic::NodeStatus::Warn;
}

void FailsafeManager::update(uint32_t nowMs) {
    for (uint8_t index = 0; index < TRACKED_NODE_COUNT; index++) {
        statusByTrackedNode_[index] = calculateStatus(lastRxByTrackedNode_[index], nowMs);
        if (statusByTrackedNode_[index] == SmartTraffic::NodeStatus::Degraded
            || statusByTrackedNode_[index] == SmartTraffic::NodeStatus::Failed
            || statusByTrackedNode_[index] == SmartTraffic::NodeStatus::Unknown) {
            consecutiveValidPackets_[index] = 0;
        }
    }
    if (!hasSeenAllNodes()) {
        operatingMode_ = SmartTraffic::OperatingMode::Init;
        return;
    }
    SmartTraffic::NodeStatus tofStatus = statusByTrackedNode_[8];
    uint8_t degradedCameras = countDegradedCameraNodes();
    uint8_t failedCameras = countFailedCameraNodes();
    if (tofStatus == SmartTraffic::NodeStatus::Failed && failedCameras >= 6) {
        operatingMode_ = SmartTraffic::OperatingMode::Failsafe;
        return;
    }
    if (tofStatus == SmartTraffic::NodeStatus::Failed || tofStatus == SmartTraffic::NodeStatus::Degraded) {
        operatingMode_ = SmartTraffic::OperatingMode::TimerFallback;
        return;
    }
    if (degradedCameras > 3) {
        operatingMode_ = SmartTraffic::OperatingMode::Degraded;
        return;
    }
    operatingMode_ = SmartTraffic::OperatingMode::Normal;
}

SmartTraffic::OperatingMode FailsafeManager::getOperatingMode() const {
    return operatingMode_;
}

SmartTraffic::NodeStatus FailsafeManager::getNodeStatus(uint8_t nodeId) const {
    uint8_t index = getTrackedIndex(nodeId);
    return index == SmartTraffic::INVALID_INDEX ? SmartTraffic::NodeStatus::Unknown : statusByTrackedNode_[index];
}

uint8_t FailsafeManager::getTrackedIndex(uint8_t nodeId) const {
    if (SmartTraffic::isCamNode(nodeId)) {
        return static_cast<uint8_t>(nodeId - SmartTraffic::FIRST_CAM_NODE_ID);
    }
    if (SmartTraffic::isTofNode(nodeId)) {
        return 8;
    }
    return SmartTraffic::INVALID_INDEX;
}

SmartTraffic::NodeStatus FailsafeManager::calculateStatus(uint32_t lastRxMs, uint32_t nowMs) const {
    if (lastRxMs == 0) {
        return nowMs >= SmartTraffic::NODE_TIMEOUT_FAIL_MS
            ? SmartTraffic::NodeStatus::Failed
            : SmartTraffic::NodeStatus::Unknown;
    }
    uint32_t ageMs = nowMs - lastRxMs;
    if (ageMs >= SmartTraffic::NODE_TIMEOUT_FAIL_MS) {
        return SmartTraffic::NodeStatus::Failed;
    }
    if (ageMs >= SmartTraffic::NODE_TIMEOUT_DEGRADE_MS) {
        return SmartTraffic::NodeStatus::Degraded;
    }
    if (ageMs >= SmartTraffic::NODE_TIMEOUT_WARN_MS) {
        return SmartTraffic::NodeStatus::Warn;
    }
    return SmartTraffic::NodeStatus::Ok;
}

uint8_t FailsafeManager::countDegradedCameraNodes() const {
    uint8_t count = 0;
    for (uint8_t index = 0; index < SmartTraffic::VEHICLE_APPROACH_COUNT; index++) {
        SmartTraffic::NodeStatus status = statusByTrackedNode_[index];
        if (status == SmartTraffic::NodeStatus::Degraded || status == SmartTraffic::NodeStatus::Failed) {
            count++;
        }
    }
    return count;
}

uint8_t FailsafeManager::countFailedCameraNodes() const {
    uint8_t count = 0;
    for (uint8_t index = 0; index < SmartTraffic::VEHICLE_APPROACH_COUNT; index++) {
        if (statusByTrackedNode_[index] == SmartTraffic::NodeStatus::Failed) {
            count++;
        }
    }
    return count;
}

bool FailsafeManager::hasSeenAllNodes() const {
    for (uint8_t index = 0; index < TRACKED_NODE_COUNT; index++) {
        if (lastRxByTrackedNode_[index] == 0) {
            return false;
        }
    }
    return true;
}
