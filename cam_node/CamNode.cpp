#include "CamNode.h"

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

CamNode::CamNode(uint8_t nodeId, const uint8_t masterMac[6], CameraDriver& cameraDriver, Inferencer& inferencer)
    : SmartTraffic::BaseNode(nodeId),
      cameraDriver_(cameraDriver),
      inferencer_(inferencer),
      lastCaptureMs_(0),
      lastHeartbeatMs_(0),
      isRadioReady_(false),
      isInferenceReady_(false) {
    memcpy(masterMac_, masterMac, sizeof(masterMac_));
}

bool CamNode::begin() {
    if (!hasValidNodeId() || !SmartTraffic::isCamNode(getNodeId())) {
        Serial.println("Invalid camera node id");
        return false;
    }
    bool isCameraReady = cameraDriver_.begin();
    isInferenceReady_ = inferencer_.begin();
    isRadioReady_ = SmartTraffic::EspNowHelper::begin();
    if (isRadioReady_) {
        isRadioReady_ = isBroadcastMac(masterMac_)
            ? SmartTraffic::EspNowHelper::addBroadcastPeer()
            : SmartTraffic::EspNowHelper::addPeer(masterMac_);
    }
    return isCameraReady && isInferenceReady_ && isRadioReady_;
}

void CamNode::update(uint32_t nowMs) {
    if (nowMs - lastCaptureMs_ >= SmartTraffic::CAM_SEND_INTERVAL_MS) {
        lastCaptureMs_ = nowMs;
        captureInferAndSend(nowMs);
    }
    if (nowMs - lastHeartbeatMs_ >= SmartTraffic::HEARTBEAT_INTERVAL_MS) {
        lastHeartbeatMs_ = nowMs;
        sendHeartbeat(nowMs);
    }
}

bool CamNode::captureInferAndSend(uint32_t nowMs) {
    camera_fb_t* frame = cameraDriver_.captureFrame();
    if (frame == nullptr) {
        InferenceResult failedResult = {};
        return sendCameraData(failedResult, nowMs);
    }
    InferenceResult result = inferencer_.run(frame);
    cameraDriver_.releaseFrame(frame);
    return sendCameraData(result, nowMs);
}

bool CamNode::sendCameraData(const InferenceResult& result, uint32_t nowMs) {
    if (!isRadioReady_) {
        return false;
    }
    SmartTraffic::CamMessage message = {};
    message.msgType = static_cast<uint8_t>(SmartTraffic::MsgType::CamData);
    message.protocolVersion = SmartTraffic::PROTOCOL_VERSION;
    message.nodeId = getNodeId();
    message.sequenceNumber = getNextDataSequenceNumber();
    message.vehicleCount = result.isValid ? result.vehicleCount : 0;
    message.confidence = result.isValid ? result.confidence : 0;
    message.statusFlags = buildStatusFlags(&result);
    message.timestamp = nowMs;
    return SmartTraffic::EspNowHelper::sendMessage(masterMac_, &message, sizeof(message));
}

bool CamNode::sendHeartbeat(uint32_t nowMs) {
    if (!isRadioReady_) {
        return false;
    }
    uint8_t statusFlags = buildStatusFlags(nullptr);
    SmartTraffic::HeartbeatMessage message = createHeartbeat(nowMs, statusFlags);
    return SmartTraffic::EspNowHelper::sendMessage(masterMac_, &message, sizeof(message));
}

uint8_t CamNode::buildStatusFlags(const InferenceResult* result) const {
    uint8_t flags = 0;
    if (cameraDriver_.isInitialized()) {
        flags |= SmartTraffic::STATUS_SENSOR_OK;
    }
    if (cameraDriver_.hasPsram()) {
        flags |= SmartTraffic::STATUS_MEMORY_OK;
    }
    if (isRadioReady_) {
        flags |= SmartTraffic::STATUS_COMMUNICATION_OK;
    }
    if (isInferenceReady_ && (result == nullptr || result->isValid)) {
        flags |= SmartTraffic::STATUS_INFERENCE_OK;
    }
    if ((flags & SmartTraffic::STATUS_SENSOR_OK) != 0 && (flags & SmartTraffic::STATUS_COMMUNICATION_OK) != 0) {
        flags |= SmartTraffic::STATUS_OK;
    }
    return flags;
}
