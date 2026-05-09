#ifndef MASTER_SENSOREVENTBUS_H
#define MASTER_SENSOREVENTBUS_H

#include <SmartTrafficShared.h>

class TrafficModel;
class FailsafeManager;

class SensorEventBus {
public:
    SensorEventBus();

    void setTrafficModel(TrafficModel* trafficModel);
    void setFailsafeManager(FailsafeManager* failsafeManager);
    void notifyCameraData(const SmartTraffic::CamMessage& message, uint32_t rxMillis);
    void notifyTofData(const SmartTraffic::TofMessage& message, uint32_t rxMillis);
    void notifyHeartbeat(const SmartTraffic::HeartbeatMessage& message, uint32_t rxMillis);

private:
    TrafficModel* trafficModel_;
    FailsafeManager* failsafeManager_;
};

#endif  // MASTER_SENSOREVENTBUS_H
