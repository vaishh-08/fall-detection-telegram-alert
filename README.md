# Fall Detection System with Telegram Alert (ESP32)

## Overview

This project implements a **Fall Detection System using ESP32 and MPU6050 accelerometer** that detects sudden falls and sends an **instant alert through Telegram**.

The system continuously monitors motion data from the accelerometer and detects abnormal acceleration patterns that indicate a fall. When a fall is detected, the ESP32 sends an alert message to a Telegram bot, notifying caregivers or family members.

This system can be used for **elderly monitoring, healthcare applications, and smart wearable safety devices**.

---

## Problem Statement

Falls are one of the leading causes of injury among elderly individuals and patients with mobility issues. If a person falls while alone, it may take a long time before someone notices and provides help.

This project aims to create a **low-cost IoT-based monitoring system** that automatically detects falls and immediately sends alerts to caregivers.

---

## Features

* Real-time motion monitoring
* Fall detection using accelerometer data
* Instant Telegram alert notification
* WiFi-enabled IoT system
* Expandable architecture for future improvements

---

## Hardware Components

| Component         | Description                          |
| ----------------- | ------------------------------------ |
| ESP32             | Microcontroller with WiFi capability |
| MPU6050           | Accelerometer and gyroscope sensor   |
| Buzzer (optional) | Local alert indicator                |
| Breadboard        | Prototype circuit platform           |
| Jumper Wires      | Electrical connections               |

---

## Software Requirements

* Arduino IDE
* ESP32 Board Package
* MPU6050 Library
* WiFi Library
* UniversalTelegramBot Library

---

## System Architecture

MPU6050 Sensor → ESP32 Controller → Fall Detection Algorithm → Telegram Alert

---

## Working Principle

1. The MPU6050 sensor measures acceleration in X, Y, and Z directions.
2. ESP32 reads the accelerometer data continuously.
3. The system calculates the **acceleration magnitude**.
4. If the magnitude exceeds a predefined threshold, a fall is detected.
5. The ESP32 sends an alert message to a Telegram bot.

---

## Fall Detection Algorithm

Step 1: Read acceleration values
(ax, ay, az)

Step 2: Compute acceleration magnitude

magnitude = √(ax² + ay² + az²)

Step 3: Compare with threshold value

Step 4: If threshold exceeded → Fall detected

Step 5: Send Telegram alert

---

## Applications

* Elderly monitoring systems
* Smart healthcare devices
* Patient safety monitoring
* Smart wearable technology
* Assisted living systems

---

## Advantages

* Low-cost implementation
* Real-time monitoring
* Wireless alert system
* Easy to expand with IoT features
* Portable system design

---

## Future Improvements

* GPS location sharing during emergency
* Mobile application monitoring
* Machine learning based fall detection
* Cloud data logging
* Wearable device integration

---

## Project Structure

fall-detection-system

docs → project documentation
firmware → ESP32 program code
hardware → hardware components and circuit details
images → circuit diagrams and project images

---

## Setup Instructions

1. Connect MPU6050 sensor to ESP32 using I2C interface.
2. Install required libraries in Arduino IDE.
3. Create a Telegram bot using **BotFather**.
4. Copy the bot token and chat ID into the program.
5. Upload the code to ESP32.
6. Power the device and test fall detection.

---

## Example Telegram Alert

⚠ Fall detected! Please check immediately.

---

## License

This project is licensed under the MIT License.

---

## Author

Vaish-08
