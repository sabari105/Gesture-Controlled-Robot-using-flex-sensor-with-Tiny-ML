#include <WiFi.h>
#include <esp_now.h>
#include <DFRobotDFPlayerMini.h>

// ==================================================
//                   DFPlayer MP3
// ==================================================
#define DF_RX 17
#define DF_TX 16
HardwareSerial MP3Serial(1);
DFRobotDFPlayerMini df;

// ==================================================
//                 Ultrasonic Sensor
// ==================================================
#define TRIG 13
#define ECHO 12

// ==================================================
//                 Motor Driver
// ==================================================
#define IN1 27
#define IN2 26
#define IN3 25
#define IN4 33
#define ENA 4
#define ENB 15

int speedPWM = 100;

// ==================================================
//             ESP-NOW DATA STRUCTURES
// ==================================================
typedef struct {
  int id;                // from flex TX, e.g. 111
  char gesture[30];      // "FORWARD", "BACKWARD", "LEFT", "RIGHT", "STOP"
} FlexPacket;

typedef struct {
  char label[20];        // "person", "wall", "chair", "stair"
} CamPacket;

FlexPacket flexData;
CamPacket camData;

// ==================================================
//        GLOBAL STATE VARIABLES
// ==================================================
String currentObject = "none";    // last camera label
String lastMovement  = "STOP";    // last flex movement used for movement voice

int lastSpokenRange  = 0;         // 0, 15, 30, 50
String lastSpokenObject = "none";

unsigned long lastSpeak = 0;
#define SPEAK_DELAY 900   // minimum gap between two df.play()

// ==================================================
//                 MOTOR CONTROL
// ==================================================
void stopMotor() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);    analogWrite(ENB, 0);
}

void forward() {
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  analogWrite(ENA, speedPWM); analogWrite(ENB, speedPWM);
}

void backward() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  analogWrite(ENA, speedPWM); analogWrite(ENB, speedPWM);
}

void leftTurn() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  analogWrite(ENA, speedPWM / 2); analogWrite(ENB, speedPWM);
}

void rightTurn() {
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  analogWrite(ENA, speedPWM); analogWrite(ENB, speedPWM / 2);
}

// ==================================================
//               ULTRASONIC
// ==================================================
float getDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long dur = pulseIn(ECHO, HIGH, 30000);
  if (dur == 0) return -1;

  return dur * 0.034 / 2.0;
}

// ==================================================
//               SPEAK FUNCTION
// ==================================================
void speak(int mp3Index) {
  if (millis() - lastSpeak < SPEAK_DELAY) return;
  df.play(mp3Index);
  lastSpeak = millis();
}

// ==================================================
//         DISTANCE → RANGE CLASSIFICATION
// ==================================================
// 75–50 cm  -> 50
// 40–30 cm  -> 30
// 25–15 cm  -> 15
// else      -> 0 (safe/other)
int getRange(float d) {
  if (d <= 0) return 0;

  if (d >= 15 && d <= 25) return 15;
  if (d >= 30 && d <= 40) return 30;
  if (d >= 50 && d <= 75) return 50;

  return 0;
}

// ==================================================
//         OBJECT + RANGE → VOICE INDEX
// ==================================================
// 0001.mp3  - Obstacle too closed, robot stopped.
// 0002.mp3  - path clear, move. (NOT used now to avoid repeat)
// 0003.mp3  - person is 50cms ahead.
// 0004.mp3  - person is 30cms ahead.
// 0005.mp3  - Wall is 50cms ahead.
// 0006.mp3  - Wall is 30cms ahead.
// 0007.mp3  - chair is 50cms ahead.
// 0008.mp3  - chair is 30cms ahead.
// 0009.mp3  - Table is 50cms ahead.   (not used)
// 0010.mp3  - Table is 30cms ahead.   (not used)
// 0011.mp3  - steps is 50cms ahead.   (use for "stair")
// 0012.mp3  - steps is 30cms ahead.   (use for "stair")
// 0013.mp3  - Move forward.
// 0014.mp3  - Move backward.
// 0015.mp3  - Move Right.
// 0016.mp3  - Move Left.
int getVoice(String obj, int range) {
  if (range == 15) {
    return 1;  // Obstacle too close
  }

  if (range == 50) {
    if (obj == "person") return 3;
    if (obj == "wall")   return 5;
    if (obj == "chair")  return 7;
    if (obj == "stair")  return 11;
  }

  if (range == 30) {
    if (obj == "person") return 4;
    if (obj == "wall")   return 6;
    if (obj == "chair")  return 8;
    if (obj == "stair")  return 12;
  }

  // No path-clear voice now to avoid repeat
  return 0;
}

// ==================================================
//                 ESP-NOW RECEIVER
// ==================================================
void onDataRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {

  if (len == sizeof(FlexPacket)) {
    memcpy(&flexData, data, sizeof(flexData));
    if (flexData.id == 111) {
      Serial.printf("FLEX: %s\n", flexData.gesture);
    }
    return;
  }

  if (len == sizeof(CamPacket)) {
    memcpy(&camData, data, sizeof(camData));
    String obj = String(camData.label);
    obj.toLowerCase();
    currentObject = obj;
    Serial.printf("CAM: %s\n", currentObject.c_str());
    return;
  }
}

// ==================================================
//                        SETUP
// ==================================================
void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  stopMotor();

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  MP3Serial.begin(9600, SERIAL_8N1, DF_RX, DF_TX);
  df.begin(MP3Serial);
  df.volume(28);

  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(onDataRecv);

  Serial.println("Receiver Ready!");
}

// ==================================================
//                        LOOP
// ==================================================
void loop() {

  float d = getDistance();
  int range = getRange(d);

  bool forwardOnly = false;   // In 15 cm range → only forward allowed

  // ============= RANGE LOGIC (A–A–15) =================

  // 15 cm range: STOP + "Obstacle too close", then ONLY FORWARD allowed
  if (range == 15) {
    forwardOnly = true;

    if (lastSpokenRange != 15) {
      stopMotor();
      int v = getVoice(currentObject, 15);  // returns 1
      if (v > 0) {
        speak(v);
        delay(1800);  // allow audio to finish
      }
      lastSpokenRange  = 15;
      lastSpokenObject = "none";
    }
  }

  // 30 or 50 cm range: STOP + "<obj> is XX cm ahead", then free movement
  else if ((range == 30 || range == 50) && currentObject != "none") {

    // speak only when object or range changed
    if (range != lastSpokenRange || currentObject != lastSpokenObject) {
      stopMotor();
      int v = getVoice(currentObject, range);
      if (v > 0) {
        speak(v);
        delay(1800);   // allow audio to finish
      }
      lastSpokenRange  = range;
      lastSpokenObject = currentObject;
    }
  }

  // Safe / outside range: reset so next time it can speak again
  else {
    // Only reset when fully safe (>75 cm) or no object
    if (d > 75 || currentObject == "none") {
      lastSpokenRange  = 0;
      lastSpokenObject = "none";
    }
  }

  // ============= FLEX MOVEMENT + MOVEMENT VOICE =============

  String g = String(flexData.gesture);

  // ---- 15 cm zone: only FORWARD allowed ----
  if (forwardOnly) {

    if (g == "FORWARD") {
      if (lastMovement != "FORWARD") {
        speak(13);   // "Move forward"
      }
      forward();
      lastMovement = "FORWARD";
    } else {
      stopMotor();
      lastMovement = "STOP";
    }
  }

  // ---- Normal / 30cm / 50cm zone: full movement (F/B/L/R) ----
  else {

    // Movement voice only when gesture changes
    if (g != lastMovement) {
      if (g == "FORWARD")      speak(13);
      else if (g == "BACKWARD") speak(14);
      else if (g == "RIGHT")    speak(15);
      else if (g == "LEFT")     speak(16);
    }

    if (g == "FORWARD")      forward();
    else if (g == "BACKWARD") backward();
    else if (g == "LEFT")     leftTurn();
    else if (g == "RIGHT")    rightTurn();
    else                      stopMotor();

    lastMovement = g;
  }

  delay(50);
}
