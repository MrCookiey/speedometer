---
tags:
   - implementation
   - hardware
   - blockers
   - speedometer
created: 2026-04-20
updated: 2026-04-25
status: active
---
# Implementation Notes & Hardware Selection

## Updated Hardware List

### Core Components

| Component | Details | Est. Cost |
|-----------|---------|-----------|
| **Raspberry Pi 5 (8GB)** | Main processor | $60 |
| **3.5" TFT LCD SPI** | 320x480, ILI9341 controller | $10-15 |
| **MCP3008 ADC** | SPI-based 10-bit ADC for analog sensors | $3-5 |
| **Micro USB to USB-C cable** | Power from OBD2/powered by car | $5 |
| **Small breadboard** | Prototyping | $5 |
| **Wire, connectors, heat shrink** | Wiring mess | $5-10 |

**Total: ~$88-105**

### LCD Pin Wiring to Pi 5

| TFT Pin | Pi 5 GPIO |
|---------|-----------|
| VCC | 3.3V |
| GND | GND |
| MOSI (DATA) | GPIO 10 (SPI MOSI) |
| SCLK (CLK) | GPIO 8 (SPI CLK) |
| CS | GPIO 9 (SPI CE0) |
| RST | GPIO 18 |
| DC | GPIO 25 |

### Key Modules Implemented

### Firmware (C++, Linux native)

1. **signal_reader** — Frequency counting via sysfs GPIO + epoll
2. **signal_converter** — Pulse → speed_kph/RPM conversion (needs IS300 scaling factors)
3. **lcd_renderer** — TFT display driver via spidev (analog dial, digital numbers, gauges)
4. **sensors** — MCP3008 ADC reads for fuel/temp/battery
5. **test_pulses** — Synthetic pulse generator for testing without car hardware
6. **main** — Orchestrator tying everything together

### Libraries Needed

- None — all Linux native (spidev, sysfs, epoll, pthread)

## Known Blockers

1. **Wiring diagram PDF is encrypted** — cannot be read. Need to manually inspect `2002_to_2005_Wiring_Diagram.pdf` for:
    - Wire colors for speedometer signals
    - Pin assignments
    - Signal type (pulses vs voltage)
    - Voltage levels
2. **IS300 VSS scaling factor** — unknown. Need to determine: how many pulses per km/h from the speed sensor
3. **Hardware not yet procured**

## Testing Strategy

- Test signal reading with PulseGenerator (synthetic pulses) first
- Test TFT rendering with hardcoded speed/RPM values before connecting to car
- Verify original cluster still works while Pi 5 is connected

## Related Notes

- [[architecture-overview]] — High-level system architecture
- [[can-bus-protocol]] — Signal protocol and connector details
- [[hardware-knowledge]] — Car-specific wiring specs
- [[signal-protection]] — Voltage divider calculations

---
**Source:** Updated 2026-04-25 — migrated from ESP32/Arduino to Raspberry Pi 5/C++.
---
