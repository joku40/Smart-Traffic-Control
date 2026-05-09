#include "SensorEventBus.h"

#include "FailsafeManager.h"
#include "TrafficModel.h"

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
