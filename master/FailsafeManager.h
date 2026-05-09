#ifndef MASTER_FAILSAFEMANAGER_H
#define MASTER_FAILSAFEMANAGER_H

#include <SmartTrafficShared.h>

#include <stdint.h>

class FailsafeManager {
public:
    FailsafeManager();

    void recordNodePacket(uint8_t nodeId, uint32_t rxMillis);
    void update(uint32_t nowMs);
    SmartTraffic::OperatingMode getOperatingMode() const;
    SmartTraffic::NodeStatus getNodeStatus(uint8_t nodeId) const;

private:
    static constexpr uint8_t TRACKED_NODE_COUNT = 9;
    static constexpr uint8_t REQUIRED_RECOVERY_PACKETS = 3;

    uint8_t getTrackedIndex(uint8_t nodeId) const;
    SmartTraffic::NodeStatus calculateStatus(uint32_t lastRxMs, uint32_t nowMs) const;
    uint8_t countDegradedCameraNodes() const;
    uint8_t countFailedCameraNodes() const;
    bool hasSeenAllNodes() const;

    uint32_t lastRxByTrackedNode_[TRACKED_NODE_COUNT];
    SmartTraffic::NodeStatus statusByTrackedNode_[TRACKED_NODE_COUNT];
    uint8_t consecutiveValidPackets_[TRACKED_NODE_COUNT];
    SmartTraffic::OperatingMode operatingMode_;
};

#endif  // MASTER_FAILSAFEMANAGER_H
