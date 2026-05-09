#ifndef CAM_NODE_CAMERADRIVER_H
#define CAM_NODE_CAMERADRIVER_H

#include "esp_camera.h"

class CameraDriver {
public:
    CameraDriver();

    bool begin();
    camera_fb_t* captureFrame();
    void releaseFrame(camera_fb_t* frame);
    bool isInitialized() const;
    bool hasPsram() const;

private:
    bool initialized_;
    bool hasPsram_;
};

#endif  // CAM_NODE_CAMERADRIVER_H
