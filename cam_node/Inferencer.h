#ifndef CAM_NODE_INFERENCER_H
#define CAM_NODE_INFERENCER_H

#include "esp_camera.h"

#include <stdint.h>

struct InferenceResult {
    bool isValid;
    uint8_t vehicleCount;
    uint8_t confidence;
    uint8_t statusFlags;
};

class Inferencer {
public:
    bool begin();
    InferenceResult run(camera_fb_t* frame);
};

#endif  // CAM_NODE_INFERENCER_H
