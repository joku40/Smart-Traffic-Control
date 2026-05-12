#include "SensorEventBus.h"

#include "board_config.h"
#include "FailsafeManager.h"
#include "TrafficModel.h"

#if SMART_TRAFFIC_HW_TEST_LOG
#include <Arduino.h>

namespace {

void logHwTestCam(const SmartTraffic::CamMessage& message, uint32_t rxMillis) {
    static uint32_t lastLogMs = 0;
    if (rxMillis - lastLogMs < 1000) {
        return;
    }
    lastLogMs = rxMillis;
    Serial.printf("[hw-test] cam node=0x%02X vehicles=%u conf=%u seq=%u\n",
                  message.nodeId,
                  static_cast<unsigned>(message.vehicleCount),
                  static_cast<unsigned>(message.confidence),
                  static_cast<unsigned>(message.sequenceNumber));
}

}  // namespace

#endif

SensorEventBus::SensorEventBus()
    : trafficModel_(nullptr),
      failsafeManager_(nullptr) {
}

void SensorEventBus::setTrafficModel(TrafficModel* trafficModel) {
    trafficModel_ = trafficModel;
}

void SensorEventBus::setFailsafeManager(FailsafeManager* failsafeManager) {
    failsafeManager_ = failsafeManager;
}

void SensorEventBus::notifyCameraData(const SmartTraffic::CamMessage& message, uint32_t rxMillis) {
    if (trafficModel_ != nullptr) {
        trafficModel_->applyCameraData(message, rxMillis);
    }
    if (failsafeManager_ != nullptr) {
        failsafeManager_->recordNodePacket(message.nodeId, rxMillis);
    }
#if SMART_TRAFFIC_HW_TEST_LOG
    logHwTestCam(message, rxMillis);
#endif
}

void SensorEventBus::notifyTofData(const SmartTraffic::TofMessage& message, uint32_t rxMillis) {
    if (trafficModel_ != nullptr) {
        trafficModel_->applyTofData(message, rxMillis);
    }
    if (failsafeManager_ != nullptr) {
        failsafeManager_->recordNodePacket(message.nodeId, rxMillis);
    }
}

void SensorEventBus::notifyHeartbeat(const SmartTraffic::HeartbeatMessage& message, uint32_t rxMillis) {
    if (failsafeManager_ != nullptr) {
        failsafeManager_->recordNodePacket(message.nodeId, rxMillis);
    }
}
