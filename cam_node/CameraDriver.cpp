#include "CameraDriver.h"

#include "Arduino.h"
#include "board_config.h"

CameraDriver::CameraDriver()
    : initialized_(false),
      hasPsram_(false) {
}

bool CameraDriver::begin() {
    hasPsram_ = psramFound();
    camera_config_t config = {};
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_RGB565;
    config.frame_size = FRAMESIZE_QVGA;
    config.grab_mode = CAMERA_GRAB_LATEST;
    config.fb_location = hasPsram_ ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM;
    config.fb_count = hasPsram_ ? 2 : 1;
    esp_err_t error = esp_camera_init(&config);
    if (error != ESP_OK) {
        Serial.printf("Camera init failed with error 0x%x\n", error);
        initialized_ = false;
        return false;
    }
    sensor_t* sensor = esp_camera_sensor_get();
    if (sensor != nullptr) {
        sensor->set_vflip(sensor, 1);
    }
    initialized_ = true;
    return true;
}

camera_fb_t* CameraDriver::captureFrame() {
    if (!initialized_) {
        return nullptr;
    }
    return esp_camera_fb_get();
}

void CameraDriver::releaseFrame(camera_fb_t* frame) {
    if (frame == nullptr) {
        return;
    }
    esp_camera_fb_return(frame);
}

bool CameraDriver::isInitialized() const {
    return initialized_;
}

bool CameraDriver::hasPsram() const {
    return hasPsram_;
}
