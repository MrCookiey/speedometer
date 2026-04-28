---
tags:
   - hardware
   - wiring
   - lexus-is300
   - signals
created: 2026-04-21
updated: 2026-04-25
status: active
---
# Hardware Knowledge

Car-specific wiring specs, signal types, and implementation references for the 2002 Lexus IS300.

## Key Topics

### Wiring Diagram

The [[2002_to_2005_Wiring_Diagram.pdf|wiring diagram PDF]] contains the factory pinouts for the instrument cluster. Wire colors and connector assignments must be manually verified — it is currently encrypted and unreadable by standard tools.

### VSS Signal

- **Source:** ABS/TRAC ECU
- **Connector A, Pin 12** — speed pulse (frequency proportional to speed)
- **Signal Type:** Pulse signal, Pi 5 reads via GPIO interrupt (epoll)

### Tach Signal

- **Source:** ECU, pin E4-P16
- **Connector A, Pin 14** — black wire
- **Signal Type:** Pulse (one per ignition event), ~0-200 Hz (0-8000 RPM)
- **Note:** V8 swaps require signal converter (Dakota Digital)

### Other Gauges (Fuel, Temp, Oil, MPG)

- Use MPX (Toyota Bean multiplex) protocol — cannot be read via GPIO/ADC
- Requires Canverter2 or external sensors on the Pi 5

## ESP32-S3 Hardware Requirements

### MCU: ESP32-S3-DevKitC-1 (8MB PSRAM)

| Spec | Value |
|------|-------|
| Module | ESP32-S3-WROOM-1-N4R8 (4MB Flash, 8MB PSRAM) |
| CPU | Dual-core 240 MHz (Xtensa LX7) |
| SRAM | 520 KB internal + 8 MB PSRAM |
| GPIO | 30+ usable pins (all interrupt-capable) |
| ADC | 2× 12-bit ADC (18 channels) — **no MCP3008 needed!** |
| SPI | Hardware SPI at 40MHz (HSPI + VSPI) |
| UART | 3× hardware UART |
| USB | USB-C (power + debug + flash) |
| Temp | -40°C to +85°C (industrial grade) |
| Price | $12-18 |

### GPIO Pin Assignments (ESP32-S3)

| Signal | ESP32-S3 Pin | Function | IS300 Source |
|--------|-------------|----------|--------------|
| VSS | GPIO 33 | EXT_INT0 (input) | A-12 (ABS ECU) |
| Tach | GPIO 43 | EXT_INT1 (input) | A-14 (ECU), black wire |
| Fuel | GPIO 37 | ADC1_CH3 (12-bit ADC) | External sender |
| Battery | GPIO 39 | ADC1_CH5 (12-bit ADC) | Voltage divider |
| TFT CS | GPIO 5 | SPI HSPI_CS | TFT LCD |
| TFT SCLK | GPIO 6 | SPI HSPI_CLK | TFT LCD |
| TFT MOSI | GPIO 7 | SPI HSPI_MOSI | TFT LCD |
| TFT DC | GPIO 44 | GPIO output | TFT LCD |
| TFT RST | GPIO 42 | GPIO output | TFT LCD |
| Status LED | GPIO 11 | GPIO output | Built-in LED |
| UART TX | GPIO 1 | UART1 TX | → Pi 5 RX |
| UART RX | GPIO 2 | UART1 RX | ← Pi 5 TX |
| 3.3V Out | GPIO 3 | Power output | TFT, Sensors |
| GND | GPIO 9/10 | Ground | Common |

### SPI Pins for TFT LCD

| TFT Pin | ESP32-S3 Pin | SPI Bus |
|---------|-------------|---------|
| MOSI | GPIO 7 | HSPI |
| SCLK | GPIO 6 | HSPI |
| CS | GPIO 5 | HSPI |
| DC | GPIO 44 | GPIO |
| RST | GPIO 42 | GPIO |
| BL | GPIO 3 (via 220Ω) | 3.3V |

### ADC Channels (Built-in 12-bit ADC)

| Channel | ESP32-S3 Pin | Sensor | Divider |
|---------|-------------|--------|---------|
| ADC1_CH3 | GPIO 37 | Fuel sender | 10K pull-up |
| ADC1_CH5 | GPIO 39 | Battery voltage | 47K/10K divider |

**Note**: ESP32-S3 has built-in ADC — no MCP3008 needed! This saves $4 and a component.

### Power Supply

| Component | Part | Function |
|-----------|------|----------|
| Buck Converter | MP2307 12V→3.3V | Powers ESP32 + TFT |
| Capacitor | 100uF electrolytic | 3.3V rail decoupling |
| Capacitor | 0.1uF ceramic | Noise filtering |

### Signal Protection (per input pin)

| Component | Qty | Purpose |
|-----------|-----|---------|
| 10K resistor | 2 | Pull-down (prevent floating) |
| 1N4148 diode | 2 | Clamp overvoltage spikes |
| 0.1uF capacitor | 2 | Filter noise |
| Voltage divider resistors | 3 | Step down car voltage |

## Related Notes

- [[architecture-overview]] — High-level architecture and data flow
- [[can-bus-protocol]] — Signal protocol details and data fields
- [[data-pipeline]] — Pipeline stages and hardware signal flow
- [[implementation-notes]] — Hardware list, libraries, known blockers
- [[signal-protection]] — Voltage divider calculations for signal protection

---
