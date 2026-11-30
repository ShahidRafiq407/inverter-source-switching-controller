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
