#include "DataReceiver.h"

#include <Arduino.h>
#include <string.h>

namespace {

DataReceiver* activeReceiver = nullptr;

}  // namespace

DataReceiver::DataReceiver()
    : writeIndex_(0),
      readIndex_(0),
      packetCount_(0),
      queue_{},
      lastSequenceByNode_{},
      hasSequenceByNode_{} {
}

bool DataReceiver::begin() {
    activeReceiver = this;
    if (!SmartTraffic::EspNowHelper::begin()) {
        return false;
    }
    return SmartTraffic::EspNowHelper::registerReceiveCallback(onReceive);
}

void DataReceiver::process(uint32_t nowMs, SensorEventBus& eventBus) {
    (void)nowMs;
    ReceivedPacket packet = {};
    while (popPacket(packet)) {
        dispatchPacket(packet, eventBus);
    }
}

#if ESP_IDF_VERSION_MAJOR >= 5
void DataReceiver::onReceive(const esp_now_recv_info_t* receiveInfo, const uint8_t* data, int length) {
    (void)receiveInfo;
    enqueuePacket(data, length);
}
#else
void DataReceiver::onReceive(const uint8_t* mac, const uint8_t* data, int length) {
    (void)mac;
    enqueuePacket(data, length);
}
#endif

void DataReceiver::enqueuePacket(const uint8_t* data, int length) {
    if (activeReceiver == nullptr || data == nullptr || length <= 0 || length > MAX_PACKET_SIZE) {
        return;
    }
    if (activeReceiver->packetCount_ >= QUEUE_CAPACITY) {
        return;
    }
    uint8_t index = activeReceiver->writeIndex_;
    memcpy(activeReceiver->queue_[index].data, data, static_cast<size_t>(length));
    activeReceiver->queue_[index].length = static_cast<uint8_t>(length);
    activeReceiver->queue_[index].rxMillis = millis();
    activeReceiver->writeIndex_ = static_cast<uint8_t>((index + 1) % QUEUE_CAPACITY);
    activeReceiver->packetCount_++;
}

bool DataReceiver::popPacket(ReceivedPacket& packet) {
    if (packetCount_ == 0) {
        return false;
    }
    uint8_t index = readIndex_;
    noInterrupts();
    memcpy(&packet, &queue_[index], sizeof(ReceivedPacket));
    readIndex_ = static_cast<uint8_t>((index + 1) % QUEUE_CAPACITY);
    packetCount_--;
    interrupts();
    return true;
}

bool DataReceiver::dispatchPacket(const ReceivedPacket& packet, SensorEventBus& eventBus) {
    SmartTraffic::MsgType msgType = static_cast<SmartTraffic::MsgType>(packet.data[0]);
    if (!SmartTraffic::isExpectedMessageSize(msgType, packet.length)) {
        return false;
    }
    uint8_t protocolVersion = packet.data[1];
    if (!SmartTraffic::isProtocolVersionSupported(protocolVersion)) {
        return false;
    }
    if (msgType == SmartTraffic::MsgType::CamData) {
        SmartTraffic::CamMessage message = {};
        memcpy(&message, packet.data, sizeof(message));
        if (!SmartTraffic::isCamNode(message.nodeId) || !isSequenceAccepted(message.nodeId, message.sequenceNumber)) {
            return false;
        }
        eventBus.notifyCameraData(message, packet.rxMillis);
        return true;
    }
    if (msgType == SmartTraffic::MsgType::TofData) {
        SmartTraffic::TofMessage message = {};
        memcpy(&message, packet.data, sizeof(message));
        if (!SmartTraffic::isTofNode(message.nodeId) || !isSequenceAccepted(message.nodeId, message.sequenceNumber)) {
            return false;
        }
        eventBus.notifyTofData(message, packet.rxMillis);
        return true;
    }
    if (msgType == SmartTraffic::MsgType::Heartbeat) {
        SmartTraffic::HeartbeatMessage message = {};
        memcpy(&message, packet.data, sizeof(message));
        if (!isSequenceAccepted(message.nodeId, message.sequenceNumber)) {
            return false;
        }
        eventBus.notifyHeartbeat(message, packet.rxMillis);
        return true;
    }
    return false;
}

bool DataReceiver::isSequenceAccepted(uint8_t nodeId, uint8_t sequenceNumber) {
    if (!hasSequenceByNode_[nodeId]) {
        hasSequenceByNode_[nodeId] = true;
        lastSequenceByNode_[nodeId] = sequenceNumber;
        return true;
    }
    if (lastSequenceByNode_[nodeId] == sequenceNumber) {
        return false;
    }
    lastSequenceByNode_[nodeId] = sequenceNumber;
    return true;
}
