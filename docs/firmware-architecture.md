---
tags:
   - firmware
   - architecture
   - build
   - speedometer
created: 2026-04-21
updated: 2026-04-25
status: active
---
# Firmware Architecture

Build system configuration and firmware directory layout.

## Build System

**[[Makefile]]** — Native C++ build system for Raspberry Pi 5.

- Compiler: g++ (C++17, -O2)
- Target: speedometer (static binary)
- Dependencies: pthread, spidev, sysfs GPIO
- Build: `make` / `make clean` / `make run` (requires sudo)

## Directory Layout

```
Speedometer/
├── Makefile                # Build configuration
├── include/
│     ├── config.h           # Pin defs, scaling factors, display layout
│     ├── signal_reader.h    # SignalReader class + ring buffer
│     ├── signal_converter.h # SignalConverter class
│     ├── lcd_renderer.h     # LCDRenderer class + GaugeState
│     ├── spi_wrapper.h      # spidev wrapper
│     ├── sensors.h          # MCP3008 ADC interface
│     └── test_pulses.h      # PulseGenerator + TestScenario
├── src/
│     ├── main.cpp           # Entry point + main loop
│     ├── signal_reader.cpp # Frequency measurement via epoll + ring buffer
│     ├── signal_converter.cpp # Speed/RPM conversion impl
│     ├── lcd_renderer.cpp   # Display rendering impl
│     ├── lcd_drawing.cpp    # Drawing primitives (Bresenham, midpoint)
│     ├── sensors.cpp        # MCP3008 ADC implementation
│     ├── spi_wrapper.cpp    # spidev ioctl implementation
│     └── test_pulses.cpp    # Synthetic pulse generator + scenarios
└── scripts/
     └── setup-pi.sh        # Pi 5 setup script (SPI, deps, udev)
```

## Design Principles

- **Non-blocking:** All timing driven by `std::chrono`, no blocking delays
- **ISR-safe:** Lock-free ring buffer for interrupt timestamps
- **Modular:** Signal reading, conversion, and display are independent modules
- **Testable:** PulseGenerator provides synthetic pulses for headless testing

## Related Notes

- [[implementation-notes]] — Hardware list and known blockers
- [[signal-processing]] — Frequency measurement details
- [[display-rendering]] — Rendering architecture
- [[data-pipeline]] — End-to-end data flow

---
