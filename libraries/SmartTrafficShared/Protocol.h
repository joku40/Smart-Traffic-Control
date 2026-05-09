#ifndef SMART_TRAFFIC_SHARED_PROTOCOL_H
#define SMART_TRAFFIC_SHARED_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

namespace SmartTraffic {

static constexpr uint8_t PROTOCOL_VERSION = 1;

static constexpr uint8_t FIRST_CAM_NODE_ID = 0x01;
static constexpr uint8_t LAST_CAM_NODE_ID = 0x08;
static constexpr uint8_t LAST_INTERSECTION_A_NODE_ID = 0x04;
static constexpr uint8_t TOF_NODE_ID = 0x10;
static constexpr uint8_t MASTER_NODE_ID = 0xF0;
static constexpr uint8_t INVALID_INDEX = 0xFF;

enum class MsgType : uint8_t {
    CamData = 0x01,
    TofData = 0x02,
    Heartbeat = 0x10,
    Ack = 0x20
};

enum class OperatingMode : uint8_t {
    Init,
    Normal,
    Night,
    Degraded,
    TimerFallback,
    Failsafe
};

enum class Phase : uint8_t {
    GreenNs,
    YellowNs,
    AllRed,
    PedPrestart,
    GreenEw,
    YellowEw
};

enum class NodeStatus : uint8_t {
    Unknown,
    Ok,
    Warn,
    Degraded,
    Failed
};

enum StatusFlag : uint8_t {
    STATUS_OK = 0x01,
    STATUS_SENSOR_OK = 0x02,
    STATUS_INFERENCE_OK = 0x04,
    STATUS_MEMORY_OK = 0x08,
    STATUS_COMMUNICATION_OK = 0x10
};

struct CamMessage {
    uint8_t msgType;
    uint8_t protocolVersion;
    uint8_t nodeId;
    uint8_t sequenceNumber;
    uint8_t vehicleCount;
    uint8_t confidence;
    uint8_t statusFlags;
    uint32_t timestamp;
} __attribute__((packed));

struct TofMessage {
    uint8_t msgType;
    uint8_t protocolVersion;
    uint8_t nodeId;
    uint8_t sequenceNumber;
    uint8_t presenceBitmap;
    uint16_t distances[8];
    uint8_t sensorHealth;
    uint8_t statusFlags;
    uint32_t timestamp;
} __attribute__((packed));

struct HeartbeatMessage {
    uint8_t msgType;
    uint8_t protocolVersion;
    uint8_t nodeId;
    uint8_t sequenceNumber;
    uint8_t statusFlags;
    uint32_t uptime;
} __attribute__((packed));

static_assert(sizeof(CamMessage) == 11, "CamMessage must stay 11 bytes");
static_assert(sizeof(TofMessage) == 27, "TofMessage must stay 27 bytes");
static_assert(sizeof(HeartbeatMessage) == 9, "HeartbeatMessage must stay 9 bytes");

constexpr bool isCamNode(uint8_t nodeId) {
    return nodeId >= FIRST_CAM_NODE_ID && nodeId <= LAST_CAM_NODE_ID;
}

constexpr bool isTofNode(uint8_t nodeId) {
    return nodeId == TOF_NODE_ID;
}

constexpr bool isMasterNode(uint8_t nodeId) {
    return nodeId == MASTER_NODE_ID;
}

constexpr uint8_t getIntersectionIndex(uint8_t nodeId) {
    return isCamNode(nodeId) ? ((nodeId <= LAST_INTERSECTION_A_NODE_ID) ? 0 : 1) : INVALID_INDEX;
}

constexpr uint8_t getDirectionIndex(uint8_t nodeId) {
    return isCamNode(nodeId) ? static_cast<uint8_t>((nodeId - FIRST_CAM_NODE_ID) % 4) : INVALID_INDEX;
}

constexpr uint8_t getPresenceBit(uint8_t nodeId) {
    return isCamNode(nodeId) ? static_cast<uint8_t>(nodeId - FIRST_CAM_NODE_ID) : INVALID_INDEX;
}

constexpr bool isProtocolVersionSupported(uint8_t protocolVersion) {
    return protocolVersion == PROTOCOL_VERSION;
}

inline bool isExpectedMessageSize(MsgType msgType, size_t length) {
    switch (msgType) {
        case MsgType::CamData:
            return length == sizeof(CamMessage);
        case MsgType::TofData:
            return length == sizeof(TofMessage);
        case MsgType::Heartbeat:
            return length == sizeof(HeartbeatMessage);
        default:
            return false;
    }
}

}  // namespace SmartTraffic

#endif  // SMART_TRAFFIC_SHARED_PROTOCOL_H
