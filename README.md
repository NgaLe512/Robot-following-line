Dự án robot dò line nhập môn hệ thống nhúng, sử dụng giao thức truyền thông UART. File main.c chứa code chính của xe, file esp32 là code cho esp. File pdf là báo cáo của dự án
<img width="1216" height="639" alt="image" src="https://github.com/user-attachments/assets/bb5188b2-8e84-468e-abf2-7212cca1d7cd" />

# STM32 Line Following Autonomous Rover 🚗

## 📌 Project Overview

A full-stack embedded systems project featuring a high-speed autonomous line-following rover built around the STM32F401RE microcontroller. The system integrates analog IR sensors, dual DC motors, PWM motor control, and UART-based wireless telemetry for real-time monitoring and control.

The rover continuously reads sensor data, calculates line position error using a weighted algorithm, and applies a PD controller to maintain stable movement along a predefined track. The system also supports automatic sensor calibration, lost-line recovery, and finish-line detection.

---

## 🚀 Key Features

- **High-Speed Line Following**
  - Real-time line tracking using an 8-channel analog IR sensor array.

- **PD Control Algorithm**
  - Smooth and stable movement using proportional–derivative control.

- **Automatic Sensor Calibration**
  - Dynamic threshold calibration for improved accuracy under different lighting conditions.

- **Lost-Line Recovery**
  - Intelligent recovery algorithm using previous line direction memory.

- **Finish-Line Detection**
  - Detects destination area when all sensors simultaneously detect the line.

- **UART Telemetry**
  - Real-time transmission of sensor values and control error for debugging and monitoring.

- **STM32 Bare-Metal Programming**
  - Direct register-level programming without HAL libraries.

---

## 🛠 Hardware Components

- **MCU:** STM32F401RE Nucleo-64
- **Motor Driver:** BTS7960 High-Power H-Bridge
- **Motors:** GA25-300 DC Gear Motors (1300 RPM)
- **Sensors:** 8-Channel Analog IR Line Sensor
- **Wireless Communication:** ESP8266 Wi-Fi Module
- **Power Supply:**
  - 18650 Li-ion Battery Pack
  - XL4015 Buck Converter

---

## 🧠 System Architecture

The rover system is divided into five major functional blocks:

1. **Power Supply Block**
   - Supplies stable voltage to motors and control logic.

2. **Processing Block**
   - STM32F401RE handles sensor acquisition and control algorithms.

3. **Sensor Block**
   - Analog IR sensors detect black line position.

4. **Motor Control Block**
   - BTS7960 drivers receive PWM signals to control motor speed and direction.

5. **Communication Block**
   - ESP8266 transmits telemetry data wirelessly.

---
