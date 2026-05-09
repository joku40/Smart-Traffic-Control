#ifndef CAM_NODE_CAMNODE_H
#define CAM_NODE_CAMNODE_H

#include "CameraDriver.h"
#include "Inferencer.h"

#include <SmartTrafficShared.h>

class CamNode : public SmartTraffic::BaseNode {
public:
    CamNode(uint8_t nodeId, const uint8_t masterMac[6], CameraDriver& cameraDriver, Inferencer& inferencer);

    bool begin() override;
    void update(uint32_t nowMs) override;

private:
    bool captureInferAndSend(uint32_t nowMs);
    bool sendCameraData(const InferenceResult& result, uint32_t nowMs);
    bool sendHeartbeat(uint32_t nowMs);
    uint8_t buildStatusFlags(const InferenceResult* result) const;

    uint8_t masterMac_[6];
    CameraDriver& cameraDriver_;
    Inferencer& inferencer_;
    uint32_t lastCaptureMs_;
    uint32_t lastHeartbeatMs_;
    bool isRadioReady_;
    bool isInferenceReady_;
};

#endif  // CAM_NODE_CAMNODE_H
