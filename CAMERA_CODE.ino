#include <sabari_robot1_inferencing.h>
#include "edge-impulse-sdk/dsp/image/image.hpp"
#include "esp_camera.h"
#include <WiFi.h>
#include <esp_now.h>

/**************** CAMERA: AI THINKER ****************/
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

#define EI_CAMERA_RAW_FRAME_BUFFER_COLS 320
#define EI_CAMERA_RAW_FRAME_BUFFER_ROWS 240
#define EI_CAMERA_FRAME_BYTE_SIZE 3

uint8_t *snapshot_buf;
bool debug_nn = false;
bool is_initialised = false;

/************ CAMERA CONFIG ************/
camera_config_t camera_config = {
  .pin_pwdn = PWDN_GPIO_NUM,
  .pin_reset = RESET_GPIO_NUM,
  .pin_xclk = XCLK_GPIO_NUM,
  .pin_sscb_sda = SIOD_GPIO_NUM,
  .pin_sscb_scl = SIOC_GPIO_NUM,
  .pin_d7 = Y9_GPIO_NUM,
  .pin_d6 = Y8_GPIO_NUM,
  .pin_d5 = Y7_GPIO_NUM,
  .pin_d4 = Y6_GPIO_NUM,
  .pin_d3 = Y5_GPIO_NUM,
  .pin_d2 = Y4_GPIO_NUM,
  .pin_d1 = Y3_GPIO_NUM,
  .pin_d0 = Y2_GPIO_NUM,
  .pin_vsync = VSYNC_GPIO_NUM,
  .pin_href = HREF_GPIO_NUM,
  .pin_pclk = PCLK_GPIO_NUM,
  .xclk_freq_hz = 20000000,
  .ledc_timer = LEDC_TIMER_0,
  .ledc_channel = LEDC_CHANNEL_0,
  .pixel_format = PIXFORMAT_JPEG,
  .frame_size = FRAMESIZE_QVGA,
  .jpeg_quality = 12,
  .fb_count = 1,
  .fb_location = CAMERA_FB_IN_PSRAM,
  .grab_mode = CAMERA_GRAB_WHEN_EMPTY
};

/************ ESP-NOW CONFIG ************/
uint8_t receiverMAC[] = {0x00, 0x4B, 0x12, 0x3A, 0xD4, 0xFC};

typedef struct {
  char label[20];
} struct_message;

struct_message txData;

void onDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.print("ESP-NOW: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "SUCCESS" : "FAIL");
}
bool ei_camera_init() {

  if (is_initialised) return true;

  if (esp_camera_init(&camera_config) != ESP_OK) {
    Serial.println("Camera init failed");
    return false;
  }

  sensor_t *s = esp_camera_sensor_get();
  if (s->id.PID == OV3660_PID) {
    s->set_vflip(s, 1);
    s->set_brightness(s, 1);
    s->set_saturation(s, 0);
  }

  is_initialised = true;
  return true;
}

/********* CAPTURE IMAGE *********/
bool ei_camera_capture(uint32_t img_width, uint32_t img_height, uint8_t *out_buf) {

  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("FB grab failed");
    return false;
  }

  bool ok = fmt2rgb888(fb->buf, fb->len, PIXFORMAT_JPEG, snapshot_buf);
  esp_camera_fb_return(fb);

  if (!ok) return false;

  if (img_width != 320 || img_height != 240) {
    ei::image::processing::crop_and_interpolate_rgb888(
      out_buf,
      320, 240,
      out_buf,
      img_width, img_height
    );
  }

  return true;
}

/********* EI GET PIXEL DATA *********/
static int ei_camera_get_data(size_t offset, size_t length, float *out_ptr) {

  size_t index = offset * 3;

  for (size_t i = 0; i < length; i++) {
    out_ptr[i] =
      (snapshot_buf[index + 2] << 16) |
      (snapshot_buf[index + 1] << 8) |
       snapshot_buf[index];
    index += 3;
  }

  return 0;
}
void setup() {

  Serial.begin(115200);
  delay(400);

  Serial.println("ESP32-CAM EI + ESP-NOW TX");

  if (!ei_camera_init()) {
    Serial.println("Camera init FAILED");
    while (1);
  }

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    while (1);
  }

  esp_now_register_send_cb(onDataSent);

  esp_now_peer_info_t peer{};
  memcpy(peer.peer_addr, receiverMAC, 6);
  peer.channel = 1;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  Serial.println("Setup OK");
}

void loop() {

  snapshot_buf = (uint8_t*)malloc(320 * 240 * 3);
  if (!snapshot_buf) return;

  ei::signal_t signal;
  signal.total_length = EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT;
  signal.get_data = &ei_camera_get_data;

  if (!ei_camera_capture(
        EI_CLASSIFIER_INPUT_WIDTH,
        EI_CLASSIFIER_INPUT_HEIGHT,
        snapshot_buf)) {
    free(snapshot_buf);
    return;
  }

  ei_impulse_result_t result;
  if (run_classifier(&signal, &result, debug_nn) != EI_IMPULSE_OK) {
    free(snapshot_buf);
    return;
  }

  float bestScore = 0;
  String bestLabel = "";

  for (int i = 0; i < result.bounding_boxes_count; i++) {
    auto bb = result.bounding_boxes[i];
    if (bb.value == 0) continue;

    Serial.printf("Box: %s (%.2f)\n", bb.label, bb.value);

    if (bb.value > bestScore) {
      bestScore = bb.value;
      bestLabel = bb.label;
    }
  }

  if (bestScore > 0.60) {
    bestLabel.toLowerCase();
    strncpy(txData.label, bestLabel.c_str(), sizeof(txData.label) - 1);
    txData.label[19] = '\0';

    Serial.printf("SEND: %s\n", txData.label);
    esp_now_send(receiverMAC, (uint8_t*)&txData, sizeof(txData));
  }

  free(snapshot_buf);
  delay(120);
}
