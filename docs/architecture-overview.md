---
tags:
   - architecture
   - overview
   - speedometer
created: 2026-04-20
updated: 2026-04-25
status: active
---
# Speedometer Project Knowledge Base

This folder contains all domain knowledge, technical protocols, and implementation details for building a standalone LCD speedometer for a 2002 Lexus IS300.

## Project Overview

A standalone LCD speedometer system that taps into the existing factory wiring from the vehicle's instrument cluster, processes the VSS/RPM signals, and displays data on a 3.5" TFT LCD while re-driving the original cluster needles.

### Components

1. **Hardware Layer:** Raspberry Pi 5 (8GB) + 3.5" TFT LCD (SPI) + existing car wiring (VSS + RPM signals).
2. **Signal Type:** Existing analog/pulse signals from factory speedometer cluster wiring (NOT CAN bus).
3. **Processing Logic:** Pi 5 reads frequency/voltage from tapped wires, converts to speed/RPM, re-generates signals for cluster + renders on LCD.
4. **Output:** 3.5" TFT LCD display (analog dial + digital readout + tachometer) + original cluster (parallel pass-through).

### Process Flow

Car VSS/RPM signals → Tapped wires → Pi 5 (frequency counting + conversion) → Replicas to cluster + TFT LCD driver

## Related Notes

- [[implementation-notes]] — Hardware list, libraries, known blockers
- [[can-bus-protocol]] — Signal protocol details and data fields
- [[data-pipeline]] — Pipeline stages and hardware signal flow
- [[hardware-knowledge]] — Car wiring specs and signal types

---
**Source:** Conversation with Cookiey on 2026-04-20.
**Updated:** 2026-04-25 — migrated from ESP32 to Raspberry Pi 5.
---
