#include "BaseNode.h"

namespace SmartTraffic {

BaseNode::BaseNode(uint8_t nodeId)
    : nodeId_(nodeId),
      dataSequenceNumber_(0),
      heartbeatSequenceNumber_(0) {
}

uint8_t BaseNode::getNodeId() const {
    return nodeId_;
}

bool BaseNode::hasValidNodeId() const {
    return isCamNode(nodeId_) || isTofNode(nodeId_) || isMasterNode(nodeId_);
}

HeartbeatMessage BaseNode::createHeartbeat(uint32_t uptimeMs, uint8_t statusFlags) {
    HeartbeatMessage message = {};
    message.msgType = static_cast<uint8_t>(MsgType::Heartbeat);
    message.protocolVersion = PROTOCOL_VERSION;
    message.nodeId = nodeId_;
    message.sequenceNumber = getNextHeartbeatSequenceNumber();
    message.statusFlags = statusFlags;
    message.uptime = uptimeMs;
    return message;
}

uint8_t BaseNode::getNextDataSequenceNumber() {
    uint8_t currentSequenceNumber = dataSequenceNumber_;
    dataSequenceNumber_++;
    return currentSequenceNumber;
}

uint8_t BaseNode::getNextHeartbeatSequenceNumber() {
    uint8_t currentSequenceNumber = heartbeatSequenceNumber_;
    heartbeatSequenceNumber_++;
    return currentSequenceNumber;
}

}  // namespace SmartTraffic
