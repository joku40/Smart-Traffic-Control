#include "TofNode.h"

#include <Arduino.h>
#include <string.h>

namespace {

bool isBroadcastMac(const uint8_t mac[6]) {
    for (uint8_t i = 0; i < 6; i++) {
        if (mac[i] != 0xFF) {
            return false;
        }
    }
    return true;
}

}  // namespace

TofNode::TofNode(uint8_t nodeId, const uint8_t masterMac[6], TofSensorArray& sensorArray)
    : SmartTraffic::BaseNode(nodeId),
      sensorArray_(sensorArray),
      lastSensorReadMs_(0),
      lastHeartbeatMs_(0),
      isRadioReady_(false),
      isSensorArrayReady_(false) {
    memcpy(masterMac_, masterMac, sizeof(masterMac_));
}

bool TofNode::begin() {
    if (!hasValidNodeId() || !SmartTraffic::isTofNode(getNodeId())) {
        Serial.println("Invalid TOF node id");
        return false;
    }
    isSensorArrayReady_ = sensorArray_.begin();
    isRadioReady_ = SmartTraffic::EspNowHelper::begin();
    if (isRadioReady_) {
        isRadioReady_ = isBroadcastMac(masterMac_)
            ? SmartTraffic::EspNowHelper::addBroadcastPeer()
            : SmartTraffic::EspNowHelper::addPeer(masterMac_);
    }
    return isSensorArrayReady_ && isRadioReady_;
}

void TofNode::update(uint32_t nowMs) {
    if (nowMs - lastSensorReadMs_ >= SmartTraffic::TOF_SEND_INTERVAL_MS) {
        lastSensorReadMs_ = nowMs;
        TofReading reading = sensorArray_.readAll(nowMs);
        isSensorArrayReady_ = sensorArray_.isReady();
        sendTofData(reading, nowMs);
    }
    if (nowMs - lastHeartbeatMs_ >= SmartTraffic::HEARTBEAT_INTERVAL_MS) {
        lastHeartbeatMs_ = nowMs;
        sendHeartbeat(nowMs);
    }
}

bool TofNode::sendTofData(const TofReading& reading, uint32_t nowMs) {
    if (!isRadioReady_) {
        return false;
    }
    SmartTraffic::TofMessage message = {};
    message.msgType = static_cast<uint8_t>(SmartTraffic::MsgType::TofData);
    message.protocolVersion = SmartTraffic::PROTOCOL_VERSION;
    message.nodeId = getNodeId();
    message.sequenceNumber = getNextDataSequenceNumber();
    message.presenceBitmap = reading.presenceBitmap;
    for (uint8_t channel = 0; channel < SmartTraffic::TOF_SENSOR_COUNT; channel++) {
        message.distances[channel] = reading.distances[channel];
    }
    message.sensorHealth = reading.sensorHealth;
    message.statusFlags = buildStatusFlags(&reading);
    message.timestamp = nowMs;
    return SmartTraffic::EspNowHelper::sendMessage(masterMac_, &message, sizeof(message));
}

bool TofNode::sendHeartbeat(uint32_t nowMs) {
    if (!isRadioReady_) {
        return false;
    }
    uint8_t statusFlags = buildStatusFlags(nullptr);
    SmartTraffic::HeartbeatMessage message = createHeartbeat(nowMs, statusFlags);
    return SmartTraffic::EspNowHelper::sendMessage(masterMac_, &message, sizeof(message));
}

uint8_t TofNode::buildStatusFlags(const TofReading* reading) const {
    uint8_t flags = 0;
    if (isRadioReady_) {
        flags |= SmartTraffic::STATUS_COMMUNICATION_OK;
    }
    if (isSensorArrayReady_ && (reading == nullptr || reading->sensorHealth != 0)) {
        flags |= SmartTraffic::STATUS_SENSOR_OK;
    }
    if ((flags & SmartTraffic::STATUS_SENSOR_OK) != 0 && (flags & SmartTraffic::STATUS_COMMUNICATION_OK) != 0) {
        flags |= SmartTraffic::STATUS_OK;
    }
    return flags;
}
