#ifndef TOF_NODE_TOFNODE_H
#define TOF_NODE_TOFNODE_H

#include "TofSensorArray.h"

#include <SmartTrafficShared.h>

class TofNode : public SmartTraffic::BaseNode {
public:
    TofNode(uint8_t nodeId, const uint8_t masterMac[6], TofSensorArray& sensorArray);

    bool begin() override;
    void update(uint32_t nowMs) override;

private:
    bool sendTofData(const TofReading& reading, uint32_t nowMs);
    bool sendHeartbeat(uint32_t nowMs);
    uint8_t buildStatusFlags(const TofReading* reading) const;

    uint8_t masterMac_[6];
    TofSensorArray& sensorArray_;
    uint32_t lastSensorReadMs_;
    uint32_t lastHeartbeatMs_;
    bool isRadioReady_;
    bool isSensorArrayReady_;
};

#endif  // TOF_NODE_TOFNODE_H
