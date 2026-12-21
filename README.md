# Smart-Home-Security
# 🏠 Smart Home Security System

**An IoT-Based Smart Home Security and Fire Detection System Using ESP32**

## 📌 Project Overview

Smart Home Security is an Internet of Things (IoT)-based security system designed to detect potential fire hazards and smoke in a residential environment.

The system uses an ESP32 microcontroller integrated with smoke and flame sensors to monitor environmental conditions. When a potential hazard is detected, the system activates warning indicators and an automatic water-spraying mechanism.

The system also supports remote monitoring through Blynk and MQTT communication.

## 🎯 Project Objectives

- Detect smoke and potential fire hazards automatically.
- Monitor environmental conditions using ESP32.
- Activate an alarm when dangerous conditions are detected.
- Automatically control a water pump using a relay.
- Direct the water hose toward the detected fire location.
- Provide remote monitoring through IoT communication.

## ⚙️ Hardware Components

| No. | Component | Function |
|---|---|---|
| 1 | ESP32 | Main microcontroller |
| 2 | MQ-2 Sensor | Smoke and gas detection |
| 3 | KY-026 Flame Sensor | Flame detection |
| 4 | Servo Motor 1 | Flame sensor positioning |
| 5 | Servo Motor 2 | Water hose positioning |
| 6 | Relay Module | Water pump control |
| 7 | Mini Water Pump | Water spraying |
| 8 | Buzzer | Audio warning |
| 9 | Red LED | Danger indicator |
| 10 | Green LED | Safe indicator |
| 11 | LCD I2C 16x2 | System information display |

## 🔄 System Workflow

1. ESP32 initializes all sensors and output components.
2. MQ-2 monitors smoke levels.
3. KY-026 monitors flame conditions.
4. The flame detection servo scans its surroundings.
5. When a flame is detected, the sensor servo stops at its current position.
6. The second servo directs the water hose toward the detected direction.
7. The relay activates the water pump after the hose reaches its target position.
8. The buzzer and LED provide warning indications.
9. Sensor and actuator information is transmitted through MQTT and Blynk.

## 📡 IoT Communication

### Blynk Monitoring

The system uses Blynk for remote monitoring.

| Virtual Pin | Description |
|---|---|
| V0 | Smoke sensor value |
| V1 | Flame sensor value |
| V2 | Security status |
| V3 | Water pump status |
| V4 | Sensor servo position |
| V5 | Water hose servo position |

### MQTT Communication

- Broker: `broker.emqx.io`
- Port: `1883`
- Topic: `smartsecurity/data`
- Data format: JSON

Example MQTT payload:

```json
{
  "asap": 120,
  "api": 3000,
  "status": "AMAN",
  "pompa": 0,
  "servo_sensor": 90,
  "servo_selang": 90
}
```

## 📂 Repository Structure

```text
Smart-Home-Security/
│
├── Arduino/
│   └── SmartSecurity.ino
│
├── Hardware/
│   ├── pin_configuration.md
│   └── wiring_diagram.png
│
├── IoT-Monitoring/
│   ├── blynk_configuration.md
│   └── mqtt_configuration.md
│
├── Images/
│   └── README.md
│
├── Documentation/
│   └── README.md
│
├── README.md
└── .gitignore
```

## 🛠️ Software and Tools

- Arduino IDE
- ESP32 Board Package
- Blynk IoT Platform
- MQTT Protocol
- MQTTX
- Wokwi Simulator
- GitHub

## 📚 Required Arduino Libraries

- LiquidCrystal_I2C
- ESP32Servo
- Blynk
- PubSubClient

## 🔌 Hardware Pin Configuration

For detailed ESP32 pin assignments, see:

[Hardware Pin Configuration](Hardware/pin_configuration.md)

## 🚀 Development Status

**Project Status: In Development**

The repository contains the firmware and supporting documentation for the Smart Home Security project. Further development includes hardware integration, testing, calibration, and system evaluation.

## 🔐 Security Notice

Wi-Fi credentials, Blynk authentication tokens, and other private configuration values must not be published in this repository.

Use private configuration files for sensitive information.

## 👨‍💻 Project Information

**Project Name:** Smart Home Security System

**Technology:** Internet of Things (IoT)

**Microcontroller:** ESP32

**Programming Language:** C/C++ (Arduino)

**Repository:** GitHub

---

*Smart Home Security – An IoT-based approach to fire detection and automated home protection.*
