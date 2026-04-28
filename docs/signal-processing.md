---
tags:
   - signal-processing
   - frequency
   - conversion
   - speedometer
created: 2026-04-21
updated: 2026-04-25
status: active
---
# Signal Processing

Pulse frequency measurement and conversion to physical units (speed, RPM).

## Modules

### Frequency Measurement

**[[src/signal_reader.cpp]]** / **[[include/signal_reader.h]]**

The `SignalReader` class uses an interrupt-driven approach:

1. `epoll()` on a GPIO pin edge — captures every rising/falling edge
2. Each pulse triggers an ISR that pushes a `steady_clock::now()` timestamp into a [[TimestampRing]] ring buffer
3. The main loop calls `getFrequency()` which counts valid samples within a rolling window
4. Frequency = pulse count / time span in seconds

Key design points:
- **Lock-free** ring buffer with power-of-two capacity (256 entries)
- **Debounced** at 100μs to filter noise
- **Rolling reset** — pulse count resets after each sample window
- Uses `epoll` for efficient event polling (no busy-wait)

### Conversion Logic

**[[src/signal_converter.cpp]]** / **[[include/signal_converter.h]]**

The `SignalConverter` class applies car-specific scaling factors:

- **Speed:** `km/h = frequency / pulses_per_km` (default: 4000 pulses/km)
- **RPM:** `RPM = (frequency / pulses_per_rev) * 60` (default: 3 pulses/rev for 2JZ-GE)

Scaling factors are configurable via `setVssPulsesPerKm()` and `setTachPulsesPerRev()`.

## Configuration

Signal scaling constants are defined in [[include/config.h]]:
- `VSS_PULSES_PER_KM = 4000.0` — needs verification from service manual
- `TACH_PULSES_PER_REV = 3.0` — for stock 2JZ-GE

## Testing

**[[src/test_pulses.cpp]]** / **[[include/test_pulses.h]]**

`PulseGenerator` class generates synthetic pulses on GPIO pins for testing without car hardware. Supports 6 predefined scenarios:
- `idle` — Stationary, engine idling
- `accelerate` — 0-160 km/h acceleration cycle
- `low-fuel` — Fuel warning threshold test
- `overheat` — Coolant temperature warning
- `battery-drop` — Battery voltage low/restore
- `redline` — Tachometer redline test

## Related Notes

- [[data-pipeline]] — Pipeline stages
- [[firmware-architecture]] — Build config and module layout
- [[can-bus-protocol]] — Signal specifications

---
