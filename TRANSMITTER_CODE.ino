#include <dummy.h>

#include <WiFi.h>
#include <esp_now.h>

// ---------------- FLEX SENSOR PINS ----------------
#define FLEX_THUMB   33
#define FLEX_INDEX   32
#define FLEX_MIDDLE  35
#define FLEX_PINKY   34

// ----------- RECEIVER MAC ADDRESS (your robot ESP32) -----------
uint8_t receiverAddress[] = {0x00, 0x4B, 0x12, 0x3A, 0xD4, 0xFC};

// ------------ DATA STRUCTURE TO SEND ------------
typedef struct {
  int id;               // 🔥 FLEX ID = 111
  char gesture[30];     // larger packet → avoids confusion
} FlexPacket;

FlexPacket myData;

// ---------- NEW ESP32 CORE 3.x SEND CALLBACK ----------
void OnDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.print("Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success ✅" : "Fail ❌");
}

void setup() {
  Serial.begin(115200);

  pinMode(FLEX_THUMB, INPUT);
  pinMode(FLEX_INDEX, INPUT);
  pinMode(FLEX_MIDDLE, INPUT);
  pinMode(FLEX_PINKY, INPUT);

  // ---------- WIFI + ESPNOW INITIALIZATION ----------
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ ESP-NOW Init Failed");
    return;
  }

  // Register send callback
  esp_now_register_send_cb(OnDataSent);

  // Add receiver as a peer
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, receiverAddress, 6);
  peerInfo.channel = 1;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("❌ Failed to add peer");
    return;
  }

  Serial.println("✅ FLEX Transmitter Ready");
  myData.id = 111;
}

void loop() {

  // Read flex sensors
  int thumb  = analogRead(FLEX_THUMB);
  int indexF = analogRead(FLEX_INDEX);
  int middle = analogRead(FLEX_MIDDLE);
  int pinky  = analogRead(FLEX_PINKY);

  Serial.printf("Thumb:%d  Index:%d  Middle:%d  Pinky:%d\n",
                thumb, indexF, middle, pinky);

  // ----------- THRESHOLDS (ADJUST IF NEEDED) -----------
  int thumbThreshold  = 80;
  int indexThreshold  = 300;
  int middleThreshold = 20;
  int pinkyThreshold  = 1060;

  // ----------- GESTURE DETECTION -----------
  // if (thumb > thumbThreshold && indexF < indexThreshold && middle < middleThreshold  && pinky < pinkyThreshold)
  //   strcpy(myData.gesture, "FORWARD");

  //

  if (indexF > indexThreshold && thumb < thumbThreshold && middle < middleThreshold  && pinky < pinkyThreshold)
    strcpy(myData.gesture, "RIGHT");

  else if (middle > middleThreshold && thumb < thumbThreshold && indexF < indexThreshold  && pinky < pinkyThreshold)
    strcpy(myData.gesture, "BACKWARD");

   else if (pinky > pinkyThreshold && thumb < thumbThreshold && indexF < indexThreshold && middle < middleThreshold)
    strcpy(myData.gesture, "FORWARD");

  else
    strcpy(myData.gesture, "STOP");

  // SEND DATA
  esp_err_t result = esp_now_send(receiverAddress, (uint8_t *)&myData, sizeof(myData));

  Serial.printf("Gesture: %s | Send Status: %s\n",
                myData.gesture,
                result == ESP_OK ? "Sent" : "Error");

  Serial.println("------------------------------");

  delay(200);
}
