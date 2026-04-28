---
tags:
   - reference
   - electronics
   - voltage-divider
   - signal-protection
created: 2026-04-21
updated: 2026-04-25
status: active
---
# Signal Protection Calculations

The Pi 5 GPIO pins are **3.3V tolerant only**. Car signals can be 5V (ECU output) or 12V (ABS ECU).
Voltage dividers are required to protect the Pi 5 inputs.

## Signal Sources

| Signal | Voltage | Source | Pin |
|--------|---------|--------|-----|
| VSS | ~5V or 12V | ABS/TRAC ECU | Connector A-12 |
| Tach | ~5V | ECU E4-P16 | Connector A-14 |

## Voltage Divider Design

Formula: `V_out = V_in * R2 / (R1 + R2)`
Goal: `V_out ≤ 3.3V` when `V_in = max_input_voltage`

### Case 1: 5V input (ECU tach signal)

- R1 = 10K, R2 = 10K → V_out = 2.5V (within 3.3V limit)
- R1 = 15K, R2 = 10K → V_out = 2.14V
- **Recommended: R1=10K, R2=10K** (equal ratio, easy to find)

### Case 2: 12V input (ABS VSS signal)

- R1 = 20K, R2 = 10K → V_out = 4.0V (**exceeds 3.3V!** — too high)
- R1 = 30K, R2 = 10K → V_out = 3.0V (safe)
- **Recommended: R1=30K, R2=10K**

### Case 3: 5V VSS signal (if ABS uses 5V)

- R1 = 10K, R2 = 10K → V_out = 2.5V (safe)
- **Recommended: R1=10K, R2=10K**

## Pull-Down Resistors

Add a **10K pull-down resistor** on each input pin (GPIO 17 and 27) to ground.
This prevents floating state when the car is off or signals are idle.

## Protection Summary

| GPIO | Signal | Input | R1 (top) | R2 (bottom) | Pull-down |
|------|--------|-------|----------|-------------|-----------|
| GPIO 17 | VSS | 5V or 12V | 10K or 30K | 10K | 10K |
| GPIO 27 | Tach | 5V | 10K | 10K | 10K |

## Additional Protection (Recommended)

- **1N4148 schottky diode** on each input — clamps overvoltage spikes
- **0.1uF ceramic capacitor** from each GPIO to ground — filters noise
- **470 ohm resistor** in series before the divider — limits current during transients

## Parts List for Protection

| Part | Qty | Cost |
|------|-----|------|
| 10K resistor (1/4W) | 6 | $0.02 each |
| 30K resistor (1/4W) | 1 | $0.02 |
| 470 ohm resistor (1/4W) | 2 | $0.02 each |
| 1N4148 diode | 2 | $0.05 each |
| 0.1uF ceramic cap | 2 | $0.02 each |

**Total extra cost: ~$0.50** — worth it to avoid frying the Pi 5.

## Related Notes

- [[implementation-notes]] — Hardware list and blockers
- [[hardware-knowledge]] — GPIO pin assignments

---
