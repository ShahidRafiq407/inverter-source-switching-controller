# Inverter Source Switching Controller

ESP32 relay-control project for inverter source selection in a reverse EV charging concept, with filtered voltage readings and remote status.

**Full build guide:** wiring, parts list, firmware notes and bench photos are in the [complete Inverter Source Switching Controller guide on SMB Robotics](https://smbrobotic.com/robotics-build-guides/inverter-source-switching-controller/).

**Stage** · Firmware prototype

## System overview

```mermaid
flowchart TD
    n0["Supply voltage measurements"] --> n1["ESP32 filtering"]
    n1["ESP32 filtering"] --> n2["Source-selection logic"]
    n2["Source-selection logic"] --> n3["Relay outputs and Blynk status"]
```

## Project notes

- The firmware applies supply-voltage filtering, hysteresis and mode selection before updating relay outputs.
- Blynk reports the selected mode and controller status.

## Components

| Component | Use | Verified model or detail |
| --- | --- | --- |
| ESP32 Dev Module | Runs voltage filtering and mode selection | PlatformIO esp32dev target |
| Conditioned supply-voltage input | Feeds the firmware's source-selection logic | Single ADC input |
| Relay command channels | Represent source selection and manual mode requests | Three controller logic outputs |
| Blynk dashboard | Displays controller mode and reading | Optional network telemetry |

## Pin assignments

| Board | Signal | Pin | Notes |
| --- | --- | --- | --- |
| ESP32 Dev Module | Conditioned supply-voltage ADC input | GPIO34 | Controller input after sensing and signal conditioning. |
| ESP32 Dev Module | Relay 1 logic command | GPIO2 | EV-mode output in the controller firmware. |
| ESP32 Dev Module | Relay 2 logic command | GPIO4 | Backup-mode output in the controller firmware. |
| ESP32 Dev Module | Relay 3 logic command | GPIO5 | Auxiliary manual output. |

## Setup and verification

1. Read the mode-selection and hysteresis paths in the controller documentation.
2. On an isolated logic fixture, vary a simulated ADC reading and observe mode changes and indicator outputs.
3. For this guide, the mains and load side stay disconnected.

## Configuration notes

- Pin source: src/main.cpp, SHA-256 prefix 27a700a41ff1. The documented work is the source-switching controller.

## Release notes

- The release demonstrates the ESP32 source-selection state machine with logic traces rather than energizing relays. Cloud credentials are local placeholders and network startup is disabled by default.

## Source files

- [source/firmware/platformio.ini](source/firmware/platformio.ini)
- [source/firmware/src/main.cpp](source/firmware/src/main.cpp)

## Built by SMB Robotics

This project was built and tested by [SMB Robotics](https://smbrobotic.com/), an engineering team in Pakistan. Browse more open builds in our [ESP32 project ideas we have actually built](https://smbrobotic.com/esp32-project-ideas/). Need a custom version? See our [custom robotics services](https://smbrobotic.com/custom-robotics-services/) and [custom PCB design services](https://smbrobotic.com/custom-pcb-design-services/).
