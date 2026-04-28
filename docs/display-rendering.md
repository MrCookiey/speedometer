---
tags:
   - display
   - rendering
   - lcd
   - speedometer
created: 2026-04-21
updated: 2026-04-25
status: active
---
# Display Rendering

TFT LCD rendering of analog gauges, digital readouts, and status indicators.

## Renderer

**[[src/lcd_renderer.cpp]]** / **[[include/lcd_renderer.h]]**

The `LCDRenderer` class uses direct **spidev** ioctl calls to drive the 3.5" 320x480 ILI9341 display.

### Layout (320x480 portrait)

```
+----------------------------+
|    [ Analog Speedometer Dial ]|   ← Center, 120px radius
|      [ 97 km/h ]              |   ← Digital overlay
|      [ km/h ]                 |
|                              |
|                              |
|     +------+                  |   ← Tach bar (bottom-left)
|     |  RPM |                  |
|                              |
|     [FUEL] [TEMP] [BATT]     |   ← Mini gauges (bottom-right)
+----------------------------+
```

### Key Functions

- **`drawFrame()`** — draws one complete frame (called every 50ms)
- **`drawAnalogSpeedometer()`** — full dial with tick marks, labels, and animated needle
- **`drawDigitalSpeed()`** — large centered km/h number
- **`drawTachBar()`** — horizontal bar with gradient coloring (green → yellow → red)
- **`drawMiniGauge()`** — small horizontal bar (fuel, temp, battery)
- **`drawScaleArc()`** — colored arc overlay for speedo dial
- **`drawGaugeNeedle()`** — animated needle using trigonometry

### Drawing Primitives

**[[src/lcd_drawing.cpp]]** / Drawing utilities:
- Bresenham line algorithm
- Midpoint circle algorithm
- Arc drawing for gauge scales
- Bitmap font 5x7 for text rendering

### Color Zones

| Gauge | Green | Yellow/Orange | Red |
|-------|-------|---------------|-----|
| Speedo | <70% | 70-90% | >90% |
| Tach | <75% | 75-90% | >90% |
| Fuel | >20% | — | <20% |
| Temp | 80-105°C | >105°C | >110°C |
| BATT | 11-14V | — | <10V or >14V |

### Screen Constants

Defined in [[include/config.h]]:
- `DIAL_CENTER_X/Y` — center of speedo dial
- `DIAL_RADIUS = 120` — dial size
- `SPEEDOMETER_MAX = 260` — max speed
- `TACHOMETER_MAX = 8000` — max RPM

## Related Notes

- [[data-pipeline]] — Pipeline stages
- [[firmware-architecture]] — Build config and module layout
- [[signal-processing]] — Input signal handling

---
