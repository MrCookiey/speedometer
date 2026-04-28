#pragma once

#include <cstdint>
#include <cstddef>

// ============================================================
// Gauge state — what the renderer needs to draw each frame
// ============================================================
struct GaugeState {
    float speedKmh   = 0.0f;
    float rpm        = 0.0f;
    float fuelLevel = 0.0f;        // 0.0 = empty, 1.0 = full
    float coolantC   = 0.0f;        // Celsius
    float batteryV   = 0.0f;        // Volts
};

// ============================================================
// LCDRenderer — high-level display API for ILI9341 TFT LCD
// ============================================================

class LCDRenderer {
public:
      // Initialize SPI and LCD (calls ILI9341 init sequence)
    bool begin(int spiFd, int dcPin);

      // Draw one complete frame — call every LCD_UPDATE_MS
    void drawFrame(const GaugeState& state);

      // Convenience: clear the screen with a background
    void clearDisplay();

    int spiFd() const { return _spiFd; }
    int dcPin() const { return _dcPin; }

private:
    int _spiFd = -1;
    int _dcPin = -1;

      // Gauge drawing helpers
    void drawAnalogSpeedometer(float speed, float maxSpeed);
    void drawDigitalSpeed(float speed);
    void drawTachBar(float rpm, float maxRpm);
    void drawMiniGauge(int x, int y, int w, int h, float value,
                       const char* label, const char* unit);
    void drawScaleArc(int cx, int cy, int r,
                      float startAngle, float endAngle,
                      float minVal, float maxVal, float value, int color);
    void drawNeedle(int cx, int cy, int r, float angleDeg, int color);
    void drawTickMarks(int cx, int cy, int r, const int* ticks, int tickCount);

      // Color helpers
    static uint16_t speedoColor(float speed, float maxSpeed);
    static uint16_t tachColor(float rpm, float maxRpm);
    static uint16_t fuelColor(float level);
    static uint16_t tempColor(float celsius);

      // SPI/LCD helpers
    void lcdCmd(uint8_t cmd);
    void lcdData(const uint8_t* data, size_t len);
    void lcdData16(uint16_t color);
    void fillRect(int x, int y, int w, int h, uint16_t color);
    void drawArc(int cx, int cy, int r, float startDeg, float endDeg, int color);
    void drawLine(int x1, int y1, int x2, int y2, int color);
    void drawCircle(int cx, int cy, int r, int color);
    void fillCircle(int cx, int cy, int r, int color);
};
