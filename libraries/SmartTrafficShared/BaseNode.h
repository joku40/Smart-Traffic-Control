#ifndef SMART_TRAFFIC_SHARED_BASENODE_H
#define SMART_TRAFFIC_SHARED_BASENODE_H

#include "Protocol.h"

#include <stdint.h>

namespace SmartTraffic {

/**
 * Base class for all ESP32 nodes in the traffic control network.
 */
class BaseNode {
public:
    explicit BaseNode(uint8_t nodeId);
    virtual ~BaseNode() = default;

    virtual bool begin() = 0;
    virtual void update(uint32_t nowMs) = 0;

    uint8_t getNodeId() const;
    bool hasValidNodeId() const;
    HeartbeatMessage createHeartbeat(uint32_t uptimeMs, uint8_t statusFlags);

protected:
    uint8_t getNextDataSequenceNumber();
    uint8_t getNextHeartbeatSequenceNumber();

private:
    uint8_t nodeId_;
    uint8_t dataSequenceNumber_;
    uint8_t heartbeatSequenceNumber_;
};

}  // namespace SmartTraffic

#endif  // SMART_TRAFFIC_SHARED_BASENODE_H
