# Inverter Source Switching Controller

ESP32 relay-control project for inverter source selection in a reverse EV charging concept, with filtered voltage readings and remote status.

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
