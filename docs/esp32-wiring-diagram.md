---
tags:
  - wiring
  - diagram
  - esp32-s3
  - is300
  - hardware
created: 2026-04-27
updated: 2026-04-27
status: active
---

# ESP32-S3 Wiring Diagram — 2002 Lexus IS300 Cluster

## Hardware Overview

| Component | Part | Qty |
|-----------|------|-----|
| MCU | ESP32-S3-DevKitC-1 (4MB Flash, 8MB PSRAM) | 1 |
| Display | 3.5" TFT LCD 320×480 ILI9341 (SPI) | 1 |
| Buck Converter | 12V→3.3V, 1A (e.g., MP2307) | 1 |
| Resistors | 10K (×6), 30K (×1), 470Ω (×2) | 1 set |
| Diodes | 1N4148 (Schottky) | 2 |
| Capacitors | 0.1uF ceramic | 2 |
| Wiring | Jumper wires, crimp connectors | 1 set |

---

## ESP32-S3-DevKitC Pinout (Relevant Pins)

```
┌─────────────────────────────────────────────────────────────┐
│                    ESP32-S3-DevKitC-1                        │
│                                                             │
│  USB-C ──── Power & Debug                                  │
│                                                             │
│  GPIO 1  ── TX1 (UART1) ──── Pi 5 RX (if dual-board)      │
│  GPIO 2  ── RX1 (UART1) ──── Pi 5 TX (if dual-board)      │
│                                                             │
│  GPIO 3  ── 3V3 Power Out ──── TFT VCC, Sensors VCC       │
│  GPIO 4  ── TX3 (UART3) ──── Optional debug                │
│  GPIO 5  ── SPI CS (HSPI_CS) ── TFT CS                     │
│                                                             │
│  GPIO 6  ── SPI CLK (HSPI_CLK) ── TFT SCLK                 │
│  GPIO 7  ── SPI MOSI (HSPI_MOSI) ── TFT MOSI               │
│  GPIO 8  ── SPI MISO (HSPI_MISO) ── Not used               │
│                                                             │
│  GPIO 9  ── Ground ──────────── TFT GND, Sensors GND       │
│  GPIO 10 ── Ground ──────────── TFT GND, Sensors GND       │
│                                                             │
│  GPIO 11 ── LED (built-in) ──── Status indicator           │
│                                                             │
│  GPIO 15 ── SPI CLK (VSPI) ──── Alternative SPI            │
│  GPIO 16 ── SPI MOSI (VSPI)  ──── Alternative SPI          │
│  GPIO 17 ── SPI MISO (VSPI)  ──── Not used                  │
│  GPIO 18 ── SPI CS (VSPI)    ──── Alternative SPI CS       │
│                                                             │
│  GPIO 21 ── I2C SDA ────────── Not used                     │
│  GPIO 22 ── I2C SCL ────────── Not used                     │
│                                                             │
│  GPIO 33 ── EXT_INT0 ──────── VSS Signal Input (A-12)      │
│  GPIO 34 ── ADC1_CH0 ──────── Fuel Sender (via divider)     │
│  GPIO 35 ── ADC1_CH1 ──────── Not used                      │
│  GPIO 36 ── ADC1_CH2 ──────── Not used                      │
│  GPIO 37 ── ADC1_CH3 ──────── Coolant Temp (via divider)    │
│  GPIO 38 ── ADC1_CH4 ──────── Not used                      │
│  GPIO 39 ── ADC1_CH5 ──────── Battery Voltage (via divider) │
│                                                             │
│  GPIO 40 ── Not GPIO (SPI PSRAM) ── Do not use             │
│  GPIO 41 ── Not GPIO (SPI PSRAM) ── Do not use             │
│  GPIO 42 ── Not GPIO (SPI PSRAM) ── Do not use             │
│  GPIO 43 ── EXT_INT1 ──────── Tach Signal Input (A-14)      │
│  GPIO 44 ── EXT_INT2 ──────── Optional: Turn signal L       │
│  GPIO 45 ── Not GPIO (SPI PSRAM) ── Do not use             │
│                                                             │
│  GPIO 46 ── USB_DM ────────── USB-C only                    │
│  GPIO 47 ── USB_DP ────────── USB-C only                    │
└─────────────────────────────────────────────────────────────┘
```

---

## IS300 Cluster Connectors (A + B)

The 2002 IS300 instrument cluster has **two connectors** -- Connector A (20-pin x 2 rows) and Connector B (20-pin x 2 rows).

```
+-------------------------------------------------------------+
|          Connector A (20-pin x 2 rows = 40 pins)              |
|          Facing connector (pins numbered left->right)           |
|                                                               |
|  Row 1 (Top):                                                 |
|  A-1   A-2   A-3   A-4   A-5   A-6   A-7   A-8   A-9   A-10|
|  A-11  A-12  A-13  A-14  A-15  A-16  A-17  A-18  A-19  A-20|
|                                                               |
|  Row 2 (Bottom):                                              |
|  A-21  A-22  A-23  A-24  A-25  A-26  A-27  A-28  A-29  A-30|
|  A-31  A-32  A-33  A-34  A-35  A-36  A-37  A-38  A-39  A-40|
+-------------------------------------------------------------+

Connector A Key Pins:
  A-1       -- Ignition +12V (IG1) -- Switched power
  A-3       -- Ground (GND) -------- Chassis ground
  A-5       -- Backup +12V (BAT) --- Constant power (clock memory)
  A-12      -- VSS (Speed) ------- ABS/TRAC ECU -- Pulse signal
  A-14      -- Tach (RPM) -------- ECU E4-P16 --- Black wire -- Pulse
  A-16      -- MPX Data ---------- Body ECU multiplex (fuel/temp/oil)
  A-20      -- Backlight dimmer -- PWM brightness control

+-------------------------------------------------------------+
|          Connector B (20-pin x 2 rows = 40 pins)              |
|          Facing connector (pins numbered left->right)           |
|                                                               |
|  Row 1 (Top):                                                 |
|  B-1   B-2   B-3   B-4   B-5   B-6   B-7   B-8   B-9   B-10|
|  B-11  B-12  B-13  B-14  B-15  B-16  B-17  B-18  B-19  B-20|
|                                                               |
|  Row 2 (Bottom):                                              |
|  B-21  B-22  B-23  B-24  B-25  B-26  B-27  B-28  B-29  B-30|
|  B-31  B-32  B-33  B-34  B-35  B-36  B-37  B-38  B-39  B-40|
+-------------------------------------------------------------+

Connector B Key Pins:
  B-4       -- Turn Signal L ------- Left indicator pulse
  B-6       -- Turn Signal R ------- Right indicator pulse
  B-8       -- Brake Switch -------- Brake pedal signal
  B-10      -- MPH Warning --------- Warning pulse output
  B-12      -- Check Engine -------- MIL warning
  B-14      -- Oil Pressure -------- MPX oil pressure
  B-16      -- MPG Data ------------ MPX fuel economy
  B-18      -- Cruise Control ------ Cruise status
  B-20      -- High Beam ----------- High beam indicator
  B-22      -- Seatbelt ------------ Seatbelt warning
  B-24      -- ABS Warning --------- ABS indicator
  B-26      -- TRAC Warning -------- Traction control indicator
  B-28      -- Parking Brake ------- Parking brake switch
  B-30      -- Door Warning -------- Door ajar indicator

**Note:** Connector B handles mostly **warning indicators** (turn signals, brake, MIL, etc.) and MPX data for secondary gauges. For a standalone display, you only need to tap Connector A for VSS, Tach, Power, and Ground. MPX signals (fuel, temp, oil) require a Canverter2 or external sensors.

---

## Complete Wiring Diagram

```
┌──────────────────────────────────────────────────────────────────┐
│                    2002 Lexus IS300                                │
│                                                                  │
│  [Instrument Cluster Connector A]                                 │
│                                                                  │
│  Pin A-12  ──[VSS Signal]────────────────────────────────────┐   │
│               (Pulse from ABS ECU, ~5V or 12V)               │   │
│               │                                                │   │
│               ├─[30K]──┬──[GPIO 33] ESP32-S3                  │   │
│               │        │      (VSS Input - EXT_INT0)          │   │
│               │        ├─[10K]── GND (pull-down)              │   │
│               │        ├─[1N4148]── GND (clamp, cathode to GND)│   │
│               │        └─[0.1uF]── GND (noise filter)         │   │
│               │                                                │   │
│  Pin A-14  ──[Tach Signal]─────────────────────────────────┐  │
│               (Pulse from ECU, ~5V, black wire)             │  │
│               │                                              │  │
│               ├─[10K]──┬──[GPIO 43] ESP32-S3                │  │
│               │        │      (Tach Input - EXT_INT1)        │  │
│               │        ├─[10K]── GND (pull-down)             │  │
│               │        ├─[1N4148]── GND (clamp, cathode to GND)│
│               │        └─[0.1uF]── GND (noise filter)        │
│               │                                              │
│  Pin A-1   ──[IG1 +12V]───────────────────────────────────┤
│               (Ignition switched +12V)                      │
│               │                                             │
│  Pin A-3   ──[GND]────────────────────────────────────────┤
│               (Cluster ground)                              │
│               │                                             │
│  Pin A-5   ──[BAT +12V]───────────────────────────────────┤
│               (Constant +12V)                               │
└───────────────┼───────────────────────────────────────────┼─┘
                │                                           │
                ▼                                           ▼
┌──────────────────────────────┐   ┌──────────────────────────────────┐
│     Power Supply Circuit     │   │     ESP32-S3-DevKitC-1           │
│                              │   │                                    │
│  [IG1 +12V] ──┬──[Buck      │   │  GPIO 33 ← VSS (A-12) via        │
│                │  Conv       │   │       voltage divider (30K/10K)    │
│  (Ignition)   │  12V→3.3V   │   │                                    │
│                │  (MP2307)    │   │  GPIO 43 ← Tach (A-14) via       │
│  [BAT +12V] ──┤              │   │       voltage divider (10K/10K)    │
│                └──→ 3.3V Out  │   │                                    │
│                     (to ESP32)│   │  GPIO 5  → TFT CS (SPI CS)        │
└─────────────────┬────────────┘   │  GPIO 6  → TFT SCLK (SPI CLK)      │
                  │                │  GPIO 7  → TFT MOSI (SPI MOSI)     │
                  ▼                │  GPIO 3  → TFT VCC (3.3V power)    │
┌──────────────────────────────┐   │  GPIO 9/10 → TFT GND              │
│     ESP32-S3-DevKitC-1       │   │                                    │
│                              │   │  GPIO 37 ← Fuel (ADC1_CH3) via    │
│  GPIO 33 ← VSS Signal        │   │       voltage divider (10K/10K)   │
│  GPIO 43 ← Tach Signal       │   │  GPIO 39 ← Battery (ADC1_CH5)    │
│  GPIO 5  → TFT CS            │   │       voltage divider (20K/10K)   │
│  GPIO 6  → TFT SCLK          │   │                                    │
│  GPIO 7  → TFT MOSI          │   │  GPIO 1  → UART1 TX (→ Pi 5 RX)  │
│  GPIO 3  → TFT VCC (3.3V)    │   │  GPIO 2  → UART1 RX (← Pi 5 TX)  │
│  GPIO 9/10 → TFT GND         │   │                                    │
│  GPIO 37 ← Fuel ADC          │   │  LED (GPIO 11) → Status LED       │
│  GPIO 39 ← Battery ADC       │   │                                    │
│  GPIO 1  → UART TX (→ Pi)    │   │  USB-C → USB-C cable              │
│  GPIO 2  → UART RX (← Pi)    │   │  (power + debug + flash)          │
└──────────────────────────────┘   └──────────────────────────────────┘
                │
                ▼
┌──────────────────────────────┐
│     3.5" TFT LCD             │
│     (ILI9341, 320×480)       │
│                              │
│  VCC ──── 3.3V (GPIO 3)     │
│  GND ──── GND (GPIO 9/10)   │
│  MOSI ─── GPIO 7            │
│  SCLK ─── GPIO 6            │
│  CS ───── GPIO 5            │
│  DC ───── GPIO 44 (or free) │
│  RST ──── GPIO 42 (or free) │
│  BL ───── 3.3V (via 220Ω)   │
└──────────────────────────────┘
```

---

## Voltage Divider Calculations

### VSS Signal (GPIO 33) — ABS ECU Output

| Parameter | Value |
|-----------|-------|
| Input voltage | 5V (best case) to 12V (worst case) |
| R1 (top) | **30KΩ** |
| R2 (bottom) | **10KΩ** |
| V_out (at 12V) | 12 × 10/(30+10) = **3.0V** ✓ |
| V_out (at 5V) | 5 × 10/(30+10) = **1.25V** ✓ |
| Current at 12V | 12/(30K+10K) = **0.3mA** (negligible) |

### Tach Signal (GPIO 43) — ECU Output

| Parameter | Value |
|-----------|-------|
| Input voltage | ~5V (ECU logic level) |
| R1 (top) | **10KΩ** |
| R2 (bottom) | **10KΩ** |
| V_out | 5 × 10/(10+10) = **2.5V** ✓ |
| Current | 5/(10K+10K) = **0.25mA** (negligible) |

### Fuel Sender (GPIO 37) — ADC1_CH3

| Parameter | Value |
|-----------|-------|
| ADC Reference | 3.3V (ESP32-S3 internal) |
| ADC Resolution | 12-bit (0-4095) |
| Fuel sender: Full | ~10Ω |
| Fuel sender: Empty | ~200Ω |
| R1 (pull-up) | **10KΩ** to 3.3V |
| V_full | 3.3 × 10/(10K+10) ≈ **3.29V** → ADC ~4080 |
| V_empty | 3.3 × 200/(10K+200) ≈ **0.065V** → ADC ~81 |

### Battery Voltage (GPIO 39) — ADC1_CH5

| Parameter | Value |
|-----------|-------|
| ADC Reference | 3.3V |
| R1 (top) | **20KΩ** |
| R2 (bottom) | **10KΩ** |
| V_out (at 14.4V) | 14.4 × 10/(20+10) = **4.8V** ⚠️ **EXCEEDS 3.3V!** |
| **Fix: R1 = 30KΩ** | 14.4 × 10/(30+10) = **3.6V** ⚠️ Still high! |
| **Fix: R1 = 47KΩ** | 14.4 × 10/(47+10) = **2.52V** ✓ |

**Updated Battery Divider: R1 = 47KΩ, R2 = 10KΩ**

| Car Voltage | V_out (ESP32) | ADC Value |
|-------------|---------------|-----------|
| 10.0V (low) | 1.75V | 2172 |
| 12.0V (engine off) | 2.10V | 2605 |
| 13.8V (idle) | 2.41V | 2990 |
| 14.4V (alternator) | 2.52V | 3129 |
| 15.0V (overcharge) | 2.62V | 3254 |

---

## Component List (BOM)

| Part | Value | Qty | Cost |
|------|-------|-----|------|
| Resistor | 10KΩ 1/4W | 4 | $0.08 |
| Resistor | 30KΩ 1/4W | 1 | $0.02 |
| Resistor | 47KΩ 1/4W | 1 | $0.02 |
| Resistor | 470Ω 1/4W | 1 | $0.02 |
| Diode | 1N4148 (Schottky) | 2 | $0.10 |
| Capacitor | 0.1uF ceramic 0805 | 2 | $0.04 |
| Buck Converter | MP2307 12V→3.3V module | 1 | $2.00 |
| MCU | ESP32-S3-DevKitC-1 (8MB PSRAM) | 1 | $12-18 |
| Display | 3.5" TFT LCD 320×480 ILI9341 | 1 | $10-15 |
| Jumper wires | Male-to-female | 10+ | $3.00 |
| Crimp connectors | Assorted | 1 set | $3.00 |
| Heat shrink | Assorted | 1 pack | $2.00 |
| **Total** | | | **~$33-48** |

---

## ESP32-S3 Pin Assignment Summary

| ESP32-S3 Pin | Function | IS300 Source | Wire Color |
|--------------|----------|--------------|------------|
| **GPIO 33** | VSS Input (EXT_INT0) | A-12 (ABS ECU) | ? (verify) |
| **GPIO 43** | Tach Input (EXT_INT1) | A-14 (ECU) | Black |
| **GPIO 37** | Fuel ADC (ADC1_CH3) | External sender | ? |
| **GPIO 39** | Battery ADC (ADC1_CH5) | External tap | ? |
| **GPIO 5** | TFT SPI CS | — | — |
| **GPIO 6** | TFT SPI CLK | — | — |
| **GPIO 7** | TFT SPI MOSI | — | — |
| **GPIO 44** | TFT DC (Data/Command) | — | — |
| **GPIO 42** | TFT RST (Reset) | — | — |
| **GPIO 3** | 3.3V Power Out | Buck converter | — |
| **GPIO 9/10** | GND | Common ground | — |
| **GPIO 1** | UART1 TX → Pi 5 | Pi 5 RX | — |
| **GPIO 2** | UART1 RX ← Pi 5 | Pi 5 TX | — |
| **GPIO 11** | Status LED | Built-in LED | — |
| **USB-C** | Power + Debug | USB-C cable | — |

---

## Power Supply Circuit

```
┌─────────────────────────────────────────────────────────┐
│                    Car Harness                           │
│                                                         │
│  [IG1 +12V] ──── Switched when ignition ON              │
│  [BAT +12V] ──── Constant power (always on)             │
│  [GND]      ──── Chassis ground                         │
│                                                         │
│                    ┌──────────────────┐                  │
│  IG1 +12V ──────►│                  │                  │
│                   │  MP2307 Buck     │ 3.3V Out ───────┼──► ESP32-S3 VCC
│  BAT +12V ──────►│  Converter       │                  │
│                   │  12V → 3.3V      │ GND ────────────┼──► ESP32-S3 GND
│                   └──────────────────┘                  │
│                                                         │
│  Note: Use IG1 (A-1) for ignition sensing.             │
│  ESP32-S3 powers on when IG1 goes HIGH.                │
│  ESP32-S3 enters deep-sleep when IG1 goes LOW.         │
└─────────────────────────────────────────────────────────┘
```

---

## Assembly Notes

1. **Signal Protection**: Each input (VSS, Tach) MUST have:
   - Voltage divider (R1 + R2)
   - 1N4148 Schottky diode to GND (clamp overvoltage)
   - 0.1uF capacitor to GND (noise filter)
   - 10K pull-down resistor (prevent floating)

2. **Wiring to Cluster**:
   - Use crimp connectors or solder + heat shrink
   - Do NOT cut factory wires — use spade/tap connectors
   - Pull connector A from behind cluster
   - Use test probes to back-probe pins

3. **Power**:
   - Connect to IG1 (switched) + GND
   - Buck converter handles 12V→3.3V
   - Add 100uF capacitor across 3.3V/GND near ESP32

4. **Enclosure**:
   - Small project box (e.g., Hammond 1591)
   - Mount ESP32-S3 on PCB or breadboard
   - Route wires through cable gland

5. **Testing**:
   - Test with multimeter before connecting to car
   - Verify voltage dividers output correct levels
   - Test ESP32-S3 with USB before installing in car

---

## Verification Checklist

- [ ] Measure VSS signal at A-12 with multimeter (confirm 5V or 12V)
- [ ] Measure Tach signal at A-14 (confirm ~5V, black wire)
- [ ] Verify voltage dividers: VSS → 3.0V max, Tach → 2.5V max
- [ ] Verify battery divider: 15V max → 2.62V max
- [ ] Test ESP32-S3 blink LED on GPIO 11
- [ ] Test TFT display with SPI loopback
- [ ] Test ADC readings with known voltages
- [ ] Test UART communication with Pi 5
- [ ] Install in car, verify all signals read correctly

---

**Source**: Compiled from ClubLexus, My.IS, 2JZGarage forums, ESP32-S3 datasheet, ILI9341 spec sheet.
**Updated**: 2026-04-27 — ESP32-S3 pin assignments, voltage divider calculations, complete wiring diagram.
