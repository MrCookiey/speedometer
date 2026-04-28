---
tags:
    - tasks
    - next-actions
    - speedometer
created: 2026-04-25
updated: 2026-04-25
status: active
---
# Next Actions

Prioritized tasks for the Speedometer project.

## Priority 1: Hardware Procurement

- [ ] Order Raspberry Pi 5 (8GB)
- [ ] Order 3.5" TFT LCD SPI 320x480 ILI9341
- [ ] Order MCP3008 ADC breakout
- [ ] Order signal protection components (resistors, diodes, capacitors per [[40 References/signal-protection|Signal Protection]])
- [ ] Order jumper wires, breadboard, heat shrink

## Priority 2: Wiring Diagram Investigation

- [ ] Manually inspect `2002_to_2005_Wiring_Diagram.pdf` for VSS wire color (Connector A-12)
- [ ] Confirm tach signal wire color at Connector A-14 (expected: black)
- [ ] Document wire colors and pin assignments in [[30 Notes/hardware-knowledge|Hardware Knowledge]]

## Priority 3: Signal Scaling

- [ ] Find Toyota IS300 VSS pulses-per-km specification (expected: 4000 pulses/km)
- [ ] Confirm 2JZ-GE tach pulses per revolution (expected: 3)
- [ ] Update [[include/config.h]] scaling factors once verified

## Priority 4: Pi 5 Setup & Testing

- [ ] Run `scripts/setup-pi.sh` on target Pi 5
- [ ] Verify SPI works with TFT LCD
- [ ] Test GPIO epoll interrupt reading with function generator
- [ ] Run test mode: `make run --test` with PulseGenerator
- [ ] Validate all 6 test scenarios (idle, accelerate, low-fuel, overheat, battery-drop, redline)

## Priority 5: Live Car Testing

- [ ] Wire Pi 5 to car harness (with voltage dividers per [[40 References/signal-protection|Signal Protection]])
- [ ] Verify VSS pulse reading at idle and at speed
- [ ] Verify tach pulse reading at idle and under acceleration
- [ ] Test TFT display rendering with real signals
- [ ] Verify original cluster needles still move correctly

## Open Questions

1. What is the exact VSS wire color at Connector A-12?
2. Does the 2002 IS300 ABS ECU output 5V or 12V pulses?
3. Can we read fuel/temp via MPX with a Canverter2, or do we need external sensors?
4. Do we need to re-drive cluster needles or is passive reading sufficient?

---
