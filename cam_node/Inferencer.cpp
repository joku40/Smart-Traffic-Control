#include "Inferencer.h"

#include <SmartTrafficShared.h>

extern "C" bool runSmartTrafficInference(camera_fb_t* frame, uint8_t* vehicleCount, uint8_t* confidence)
    __attribute__((weak));

bool Inferencer::begin() {
    return runSmartTrafficInference != nullptr;
}

InferenceResult Inferencer::run(camera_fb_t* frame) {
    InferenceResult result = {};
    if (frame == nullptr) {
        return result;
    }
    if (runSmartTrafficInference == nullptr) {
        return result;
    }
    uint8_t vehicleCount = 0;
    uint8_t confidence = 0;
    bool didInfer = runSmartTrafficInference(frame, &vehicleCount, &confidence);
    result.isValid = didInfer;
    result.vehicleCount = vehicleCount;
    result.confidence = confidence;
    result.statusFlags = didInfer ? SmartTraffic::STATUS_INFERENCE_OK : 0;
    return result;
}
