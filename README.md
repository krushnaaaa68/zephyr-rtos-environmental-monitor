# Multi-Sensor Environmental Monitor using Zephyr RTOS

A real-time environmental monitoring system developed using **Zephyr RTOS and ESP32**, featuring BME280 sensor integration, SSD1306 OLED display, multithreading, inter-thread communication, synchronization mechanisms, and threshold-based LED alerts.

## Project Overview

This project monitors environmental conditions using a BME280 sensor and displays real-time temperature, humidity, and atmospheric pressure readings on an SSD1306 OLED display.

The application uses Zephyr RTOS to divide system functionality into three independent threads. A message queue transfers sensor readings between threads, while a mutex and binary semaphore coordinate LED control.

The system evaluates predefined environmental thresholds and indicates abnormal conditions through LED blinking.

## Hardware Components

| Component | Description |
|---|---|
| ESP32 DevKit V1 | Main microcontroller |
| BME280 | Temperature, humidity and pressure sensor |
| SSD1306 OLED | 128 × 64 display |
| LED | Environmental status indicator |
| I²C | Sensor and display communication |

## Software and Technologies

- C Programming
- Zephyr RTOS
- ESP32
- Ubuntu Linux
- West Build System
- CMake
- DeviceTree
- Kconfig
- I²C Communication
- GPIO

## System Architecture

The application consists of three independent threads:

### 1. Sensor Thread
- Acquires temperature, humidity and pressure readings from the BME280 sensor.
- Uses Zephyr sensor APIs for sensor communication.
- Collects readings periodically at a nominal 2-second interval.
- Transfers sensor data to the monitor thread through a message queue.

### 2. Monitor Thread
- Receives sensor data from the message queue.
- Evaluates environmental parameters against predefined thresholds.
- Determines the system state as NORMAL or ALERT.
- Prints sensor readings and state transitions through the serial console.
- Updates the SSD1306 OLED display.
- Notifies the LED thread whenever the monitoring state changes.

### 3. LED Thread
- Controls the LED according to the monitoring state.
- Keeps the LED continuously ON in NORMAL mode.
- Blinks the LED in ALERT mode.
- Uses a mutex and binary semaphore for synchronization and event notification.

## Environmental Thresholds

| Parameter | Configured Threshold |
|---|---:|
| Temperature | 30 °C |
| Humidity | 60 %RH |
| Atmospheric Pressure | 102 kPa |

**Monitoring Logic:**

- **NORMAL:** All three parameters remain below their configured thresholds.
- **ALERT:** Any one parameter reaches or exceeds its configured threshold.

## RTOS Concepts Implemented

| RTOS Concept | Application |
|---|---|
| Multithreading | Independent sensor, monitor and LED threads |
| Thread Scheduling | Priority-based execution |
| Message Queue | Transfers sensor readings between threads |
| Mutex | Protects shared LED control data |
| Binary Semaphore | Notifies the LED thread of state changes |
| State Machine | Implements NORMAL and ALERT monitoring states |
| Thread Stack | Allocates execution memory for individual threads |

## Project Structure

```text
environmental_monitor_bme280/
│
├── CMakeLists.txt
├── prj.conf
├── app.overlay
│
└── src/
    └── main.c
```

### File Description

- `main.c` – Application logic, sensor acquisition, thread implementation, message queue, synchronization, OLED updates and LED control.
- `prj.conf` – Zephyr kernel and peripheral driver configuration.
- `app.overlay` – DeviceTree configuration for BME280 and SSD1306.
- `CMakeLists.txt` – Zephyr application build configuration.

## Build and Flash

### Prerequisites

- Zephyr RTOS development environment.
- West and CMake.
- Python.
- ESP32 board support.
- USB connection to ESP32 DevKit V1.

### Build the Project

Navigate to the project directory:

```bash
cd environmental_monitor_bme280
```

Build using the configured Zephyr board target:

```bash
west build -b doit_esp32_devkit_v1/esp32/procpu
```

### Flash the Firmware

```bash
west flash
```

### Monitor Serial Output

Connect to the ESP32 serial console using a suitable serial terminal to observe sensor readings and monitoring-state transitions.

## Expected System Behaviour

| Monitoring State | LED Behaviour | OLED |
|---|---|---|
| NORMAL | Continuously ON | Sensor readings and NORMAL status |
| ALERT | Blinking | Sensor readings and ALERT status |

## Learning Outcomes

Through this project, I gained practical experience in:

- Developing embedded applications using Zephyr RTOS.
- Implementing multithreaded applications on ESP32.
- Integrating environmental sensors using I²C.
- Working with Zephyr sensor and display APIs.
- Implementing inter-thread communication using message queues.
- Understanding shared-resource protection using mutexes.
- Implementing event notification using binary semaphores.
- Designing threshold-based monitoring and state machines.
- Configuring hardware using DeviceTree and Kconfig.
- Building and flashing embedded applications using West and CMake.

## Project Objective

The primary objective is to demonstrate practical implementation of real-time operating system concepts in an embedded environmental monitoring application, combining sensor interfacing, multithreading, synchronization and hardware-level control.

---

**Platform:** ESP32 DevKit V1  
**RTOS:** Zephyr RTOS  
**Language:** C  
**Project:** SWFW_5S_23
