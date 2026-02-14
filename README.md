
🧠 Gesture-Controlled Robot with Vision & Voice Navigation

 🚀 Project Overview

This project is an **intelligent gesture-controlled robotic system** designed to improve safe navigation using:

🖐️ Flex sensor–based hand gesture control
📷 Camera-based object detection (AI/ML)
📏 Ultrasonic distance sensing
🔊 Real-time voice feedback

The robot combines **human intention (gesture input)** with **environment awareness (vision + distance sensing)** to provide a safe and interactive navigation experience.

---

## 🎯 Problem Statement

Traditional robots are controlled using:

* Joysticks
* Mobile apps
* Remote controllers
* Fully autonomous systems

These systems:

* Are not intuitive for disabled users
* Do not provide real-time voice safety feedback
* Lack coordination between gesture input and obstacle detection

This project solves that by integrating gesture control + AI vision + distance-based safety logic + voice guidance.


🏗️ System Architecture

The system consists of two main units:

 1️⃣ Transmitter Unit (Gesture Side)

* Flex sensors (Thumb, Index, Middle, Pinky)
* ESP32 Microcontroller
* Wireless communication (ESP-NOW)

The flex sensors detect finger bending and convert gestures into movement commands:

* Forward
* Backward
* Left
* Right
* Stop

These commands are transmitted wirelessly to the robot.

---

 2️⃣ Receiver Unit (Robot Side)

* ESP32 microcontroller
* Camera module (AI-based object detection)
* Ultrasonic distance sensor
* Motor driver
* DFPlayer Mini voice module
* Speaker

This unit:

* Receives gesture commands
* Detects objects using AI model
* Measures obstacle distance
* Applies safety logic
* Generates voice alerts

---

 🤖  Camera Unit (AI Object Detection)

The robot uses a camera running an embedded machine learning model to detect objects such as:

* Person
* Wall
* Chair
* Stair

The detected object label is used along with distance measurement to determine robot behavior.


 📏 Distance-Based Safety Logic

The robot dynamically changes its behavior based on obstacle distance:

| Distance Range | Robot Behavior         |
| -------------- | ---------------------- |
| > 50 cm        | Normal movement        |
| 75–50 cm       | Stop & announce object |
| 40–30 cm       | Stop & warn user       |
| 25–15 cm       | Emergency stop         |
| ≤ 15 cm        | Only forward allowed   |

🔐 Safety Feature

When obstacle is too close (15 cm range):

* Robot stops immediately
* Only **forward movement using thumb gesture** is allowed
* Prevents unsafe backward or side movement



 🔊 Voice Feedback System

The robot provides real-time voice alerts such as:

* “Wall is 50 cm ahead”
* “Obstacle too close”
* “Move forward”
* “Turn left”

This improves:

* User awareness
* Safety
* Accessibility for visually impaired users

---

⚙️ How It Works (Step-by-Step)

1. User performs hand gesture
2. Flex sensors detect finger bending
3. Gesture is transmitted wirelessly
4. Robot receives gesture
5. Camera detects objects
6. Ultrasonic sensor measures distance
7. Safety logic evaluates condition
8. Robot either:

   * Moves normally
   * Stops
   * Restricts direction
9. Voice alert is played

Everything runs on embedded hardware — no cloud dependency.


 🧩 Technologies Used

* ESP32
* Flex Sensors
* ESP32-CAM
* Ultrasonic Sensor
* DFPlayer Mini
* Embedded Machine Learning
* Wireless Communication (ESP-NOW)
* C/C++ (Arduino IDE)

---

## 💡 Key Features

✅ Gesture-based control
✅ AI-powered object recognition
✅ Distance-based motion restriction
✅ Real-time voice navigation
✅ Collision prevention
✅ Cloud-independent operation
✅ Assistive robotics ready


 🌍 Applications

* Assistive robots for disabled users
* Smart wheelchairs
* Indoor navigation systems
* Human-machine interface research
* Educational robotics



 🏁 Conclusion

This project demonstrates a real-world implementation of:

* Human–robot interaction
* Embedded AI
* Safety-driven navigation logic
* Intelligent motion control

It combines gesture intention + environmental awareness + audio guidance to create a smart and user-friendly robotic system.
