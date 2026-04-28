---
tags:
   - pipeline
   - data-flow
   - speedometer
created: 2026-04-20
updated: 2026-04-25
status: active
---
# Data Pipeline Flow

## Pipeline Stages

1. **Input (Raw):** Factory VSS/RPM signals arrive at the instrument cluster via existing wiring harness.
2. **Tapping:** Pi 5 reads these signals in-line using GPIO frequency counting (pulses) or MCP3008 ADC (voltage).
3. **Processing:** Pi 5 converts raw pulse frequency → speed_kph and RPM using car-specific scaling factors.
4. **Output (Structured):** Clean data sent to TFT LCD driver (spidev) for display.
5. **Parallel Pass-Through:** Re-generated signals sent to original cluster so factory needles keep working.

## Hardware Signal Flow

```
[Car Wiring Harness]
      │
      ├─ VSS signal ──► Pi 5 GPIO (epoll frequency counter) ──► Replicas to cluster
      │
      ├─ RPM signal ──► Pi 5 GPIO (epoll frequency counter) ──► Replicas to cluster
      │
      ├─ Fuel sender ──► MCP3008 SPI ADC ──► (display on LCD)
      │
      └─ Coolant temp ──► MCP3008 SPI ADC ──► (display on LCD)

[Pi 5]
      │
      └─ TFT LCD (spidev) ──► Analog dial + digital readout + tachometer
```

## TFT LCD Display Layout (planned)

- **Main gauge:** Analog speedometer dial (big, center)
- **Secondary:** RPM bar or dial (bottom)
- **Digital:** Speed in km/h (overlay on dial)
- **Extras:** Gear indicator (P/R/N/D), coolant temp, voltage, fuel level

## Related Notes

- [[architecture-overview]] — High-level architecture
- [[signal-processing]] — Frequency measurement and conversion logic
- [[display-rendering]] — TFT LCD rendering details

---
**Source:** Updated 2026-04-25 — pipeline changed from CAN bus Python → Pi 5 C++.
---
