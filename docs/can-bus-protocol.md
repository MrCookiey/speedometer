---
tags:
   - protocol
   - can-bus
   - signals
   - lexus-is300
created: 2026-04-25
updated: 2026-04-25
status: active
---
# Signal Protocol and Data Interpretation

## Signal Details (Updated from CAN bus to existing wiring)

The 2002 Lexus IS300 speedometer uses **existing analog/pulse signals** from the factory instrument cluster wiring, not CAN bus.

### Verified from Multiple Sources (ClubLexus, My.IS, 2JZGarage)

#### Speed Signal (VSS)

- **Source:** ABS/TRAC ECU (not directly from transmission sensor — the ABS ECU generates the speed pulse based on all 4 wheel speed sensors)
- **Cluster Connector:** Connector **A, Pin 12** (A-12)
- **Location:** Behind the instrument cluster
- **Signal Type:** Pulse signal (frequency proportional to speed)
- **Pi 5 Method:** GPIO interrupt frequency counter (epoll)

#### RPM/Tach Signal

- **Source:** ECU (for 2002 — confirmed E4 Pin 16, black wire)
- **Cluster Connector:** Connector **A, Pin 14** (A-14)
- **Location:** Behind the instrument cluster
- **Wire Color:** **Black** (confirmed: E4-P16, black wire)
- **Signal Type:** Pulse signal (one pulse per ignition event)
- **Note:** The tach signal is a **dedicated analog wire**, NOT multiplexed via the MPX/CAN bus
- **Pi 5 Method:** GPIO interrupt frequency counter (epoll)
- **Important:** V8 engines count pulses differently than the 2JZ-GE (1 ignition pulse per firing vs. different tooth pattern). If engine is stock 2JZ-GE, the native signal works fine. If swapped (V8, etc.), you need a signal converter (Dakota Digital makes one).

#### Other Gauges (Fuel, Coolant Temp, Oil, MPG)

- **These use MPX (Toyota Bean multiplex) protocol** — similar to CAN bus
- The stock ECU and Body ECU communicate via MPX
- **These CANNOT be read by simple GPIO/ADC** — would require an MPX decoder or Canverter2 device
- For a standalone Pi 5 system, you'd need:
   - A **Canverter2** (all4swap) to decode/replicate MPX signals
   - Or use external sensors on the Pi 5 directly (separate fuel sender, thermistor, etc.)

## Signal Specifications (Need Verification)

| Signal | Type | Source | Connector | Wire Color | Frequency Range |
|--------|------|--------|-----------|------------|-----------------|
| VSS | Pulse | ABS/TRAC ECU | A-12 | (verify — needs manual) | ~0 Hz at idle → varies with speed |
| Tach | Pulse | ECU E4-P16 | A-14 | Black | 0-200 Hz typical (0-8000 RPM) |

## Data Fields to Track

1. **Timestamp:** Micros() from Pi 5
2. **Raw Pulse Count:** Frequency over time window
3. **Calculated Speed:** Pulse count → km/h (needs car-specific scaling factor)
4. **Calculated RPM:** Pulse count → RPM (needs car-specific scaling factor)

## Next Steps (MUST COMPLETE)

1. Verify wire color for VSS (A-12) — need to check the wiring manual
2. Determine VSS scaling: pulses per km/h (Toyota typically uses standardized specs, likely **4000 pulses/km** for the IS300 — need confirmation from service manual)
3. Determine tach signal voltage level (likely 5V or 12V pulse)
4. Check if the tach signal is 0-5V TTL compatible or requires level shifting to Pi 5 (3.3V logic)

---
**Source:** Updated 2026-04-25 after project architecture changed from CAN bus → existing wiring tap. Research added 2026-04-21 from ClubLexus, My.IS, and 2JZGarage forums.
---
