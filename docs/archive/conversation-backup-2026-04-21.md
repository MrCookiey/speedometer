---
tags:
   - archive
   - conversation-log
   - build-day
created: 2026-04-21
updated: 2026-04-25
status: archived
---
# Conversation Backup — 2026-04-21

## Project: Standalone LCD Speedometer for 2002 Lexus IS300

### Architecture

- Pi 5 reads VSS/RPM pulse signals from factory instrument cluster wiring (Connector A-12 for VSS, A-14 for tach/black wire)
- Pi 5 converts pulses to speed/RPM values
- Outputs to 3.5" TFT LCD (ILI9341, SPI, 320x480) showing analog dial + digital readout + tachometer
- Parallel pass-through to original cluster needles

### Firmware Built Today

**Project structure:**
```
Speedometer/
├── Makefile                # Native C++ build system
├── include/
│     ├── config.h           # Pin defs, scaling factors, display layout
│     ├── signal_reader.h    # Interrupt-driven frequency counter + ring buffer
│     ├── signal_converter.h # Pulse → km/h / RPM conversion
│     ├── lcd_renderer.h     # TFT display rendering API + GaugeState
│     ├── sensors.h          # MCP3008 ADC reads (fuel, temp, battery)
│     ├── spi_wrapper.h      # spidev wrapper
│     └── test_pulses.h      # PulseGenerator + TestScenario
├── src/
│     ├── main.cpp           # Main loop — time-driven, non-blocking
│     ├── signal_reader.cpp # Frequency measurement via epoll + ring buffer
│     ├── signal_converter.cpp # Speed/RPM math
│     ├── lcd_renderer.cpp   # Analog dial + digital speed + tach bar + mini gauges
│     ├── lcd_drawing.cpp    # Drawing primitives
│     ├── sensors.cpp        # MCP3008 ADC implementation
│     ├── spi_wrapper.cpp    # spidev ioctl implementation
│     └── test_pulses.cpp    # Synthetic pulse generator + scenarios
├── scripts/
│     └── setup-pi.sh        # Pi 5 setup script
└── Notes/                   # (formerly Topics/)
```

### Key Design Decisions

- Non-blocking: all timing driven by `std::chrono`, no blocking delays
- Lock-free ring buffer for interrupt timestamps (256 entries, power-of-two)
- Debounced at 100μs to filter noise
- Rolling reset: pulse count resets after each sample window
- 8-sample ADC averaging for stability

### Scaling Factors (need verification)

- VSS: 4000 pulses/km (Toyota typical, needs factory service manual confirmation)
- Tach: 3 pulses/rev (for stock 2JZ-GE engine)

### Signal Protection Required

- VSS (12V): R1=30K, R2=10K → 3.0V at Pi 5
- Tach (5V): R1=10K, R2=10K → 2.5V at Pi 5
- Plus 10K pull-down resistors, 1N4148 schottky diodes, 0.1uF ceramic caps

### Hardware List

- Raspberry Pi 5 (8GB) — $60
- 3.5" TFT LCD SPI 320x480 ILI9341 — $10-15
- MCP3008 ADC — $3-5
- Resistors/caps/diodes for signal protection — ~$0.50
- Total: ~$78-85

### Known Blockers

1. VSS wire color for Connector A-12 — needs manual inspection of wiring diagram PDF
2. VSS scaling factor — needs factory service manual confirmation
3. Tach signal voltage level — needs verification
4. Hardware not yet procured
5. Fuel/temp/oil gauges use MPX protocol — cannot be read via GPIO/ADC

### LCD Display Layout (320x480 portrait)

- Center: analog speedometer dial (120px radius) with animated needle
- Overlay: digital km/h number
- Bottom-left: horizontal tach bar (0-8000 RPM, redline 7000)
- Bottom-right: mini gauges (fuel, coolant temp, battery voltage)

### Build & Run

```bash
cd Speedometer
make            # Build
make run        # Run (requires sudo)
make test       # Test mode with synthetic pulses
```
