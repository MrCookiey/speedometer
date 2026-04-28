#include "display/lcd_renderer.h"
#include "config.h"
#include <math.h>
#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <sys/ioctl.h>
#include <cstdio>
#include <cstring>
#include <unistd.h>

// ============================================================
// GPIO helper for DC pin (sysfs-based, Pi 5 compatible)
// ============================================================

static int gpioSetup(int pin) {
    int fd = open("/sys/class/gpio/export", O_WRONLY);
    if (fd < 0) return false;
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", pin);
    write(fd, buf, strlen(buf));
    close(fd);
    usleep(100000);
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/direction", pin);
    fd = open(path, O_WRONLY);
    if (fd < 0) return false;
    const char* dir = "out";
    write(fd, dir, strlen(dir));
    close(fd);
    return true;
}

static void gpioWrite(int pin, int level) {
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/value", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0) return;
    write(fd, level ? "1" : "0", 1);
    close(fd);
}

// ============================================================
// LCDRenderer implementation
// ============================================================

bool LCDRenderer::begin(int spiFd, int dcPin) {
    _spiFd = spiFd;
    _dcPin = dcPin;
    if (!gpioSetup(dcPin)) {
        fprintf(stderr, "LCDRenderer: failed to setup GPIO %d for DC\n", dcPin);
        return false;
     }

     // ILI9341 init sequence
    lcdCmd(ILI_CMD_SWRESET);    usleep(15000);
    lcdCmd(ILI_CMD_PWRCTRL1);   lcdData16(0x2300);
    lcdCmd(ILI_CMD_PWRCTRL2);   lcdData16(0x101);
    lcdCmd(ILI_CMD_VMCTRL1);    lcdData16(0x3E00);
    lcdCmd(ILI_CMD_VMCTRL2);    lcdData16(0xB0B0);
    lcdCmd(ILI_CMD_PORCTRL);    lcdData16(0x0002);
    lcdCmd(ILI_CMD_GCTRL);      lcdData16(0x3535);
    lcdCmd(ILI_CMD_CTSLCTRL);   lcdData16(0x3F00);
    lcdCmd(ILI_CMD_PIXFMT);     lcdData16(0x55);
    lcdCmd(ILI_CMD_SLPOUT);     usleep(12000);
    lcdCmd(ILI_CMD_DISPON);     usleep(50000);
    lcdCmd(ILI_CMD_MADCTRL);    lcdData16(0x60);
    clearDisplay();
    return true;
}

void LCDRenderer::clearDisplay() {
    fillRect(0, 0, DISPLAY_W, DISPLAY_H, TFT_BLACK);
}

void LCDRenderer::lcdCmd(uint8_t cmd) {
    gpioWrite(_dcPin, 0);
    uint8_t tx[] = { cmd };
    struct spi_ioc_transfer tr = {};
    tr.tx_buf = (uintptr_t)tx; tr.rx_buf = 0; tr.len = 1;
    ioctl(_spiFd, SPI_IOC_MESSAGE(1), &tr);
}

void LCDRenderer::lcdData(const uint8_t* data, size_t len) {
    gpioWrite(_dcPin, 1);
    struct spi_ioc_transfer tr = {};
    tr.tx_buf = (uintptr_t)data; tr.rx_buf = 0; tr.len = len;
    ioctl(_spiFd, SPI_IOC_MESSAGE(1), &tr);
}

void LCDRenderer::lcdData16(uint16_t color) {
    uint8_t hi = (color >> 8) & 0xFF;
    uint8_t lo = color & 0xFF;
    lcdData(&hi, 1); lcdData(&lo, 1);
}

void LCDRenderer::fillRect(int x, int y, int w, int h, uint16_t color) {
    lcdCmd(ILI_CMD_CASET);
    uint32_t xStart = (uint32_t)x << 16;
    uint32_t xEnd = ((uint32_t)x + (uint32_t)w - 1) << 16;
    lcdData((uint8_t*)&xStart, 4);
    lcdCmd(ILI_CMD_RASET);
    uint32_t yStart = (uint32_t)y << 16;
    uint32_t yEnd = ((uint32_t)y + (uint32_t)h - 1) << 16;
    lcdData((uint8_t*)&yStart, 4);
    lcdCmd(ILI_CMD_RAMWR);
    gpioWrite(_dcPin, 1);

    uint8_t hi = (color >> 8) & 0xFF;
    uint8_t lo = color & 0xFF;
    size_t totalPixels = (size_t)w * (size_t)h;
    const size_t BATCH = 256;
    size_t bufSize = BATCH * 2;
    uint8_t* buf = new uint8_t[bufSize];
    for (size_t i = 0; i < totalPixels; i++) {
        size_t idx = i * 2;
        buf[idx] = hi; buf[idx + 1] = lo;
        if ((i + 1) % BATCH == 0 || i + 1 == totalPixels) {
            size_t sent = (i + 1) % BATCH;
            if (sent == 0) sent = BATCH;
            struct spi_ioc_transfer tr = {};
            tr.tx_buf = (uintptr_t)buf; tr.rx_buf = 0; tr.len = sent * 2;
            ioctl(_spiFd, SPI_IOC_MESSAGE(1), &tr);
         }
    }
    delete[] buf;
}

// ============================================================
// Frame — draws the complete gauge layout
// ============================================================

void LCDRenderer::drawFrame(const GaugeState& state) {
    fillRect(0, 0, DISPLAY_W, DISPLAY_H, TFT_BLACK);
    drawAnalogSpeedometer(state.speedKmh, SPEEDOMETER_MAX);
    drawDigitalSpeed(state.speedKmh);
    drawTachBar(state.rpm, TACHOMETER_MAX);
    drawMiniGauge(10, 310, 120, 30, state.fuelLevel, "FUEL", "%");
    drawMiniGauge(10, 345, 120, 30,
                    mapClamp(state.coolantC, 40.0, 120.0, 0.0, 1.0), "TEMP", "C");
    drawMiniGauge(10, 380, 120, 30,
                    mapClamp(state.batteryV, 10.0, 15.0, 0.0, 1.0), "BATT", "V");

    int highBeamX = 280, highBeamY = 40;
    int hbColor = (state.rpm > TACHOMETER_MAX * 0.9) ? TFT_RED : TFT_DARKGREY;
    fillCircle(highBeamX, highBeamY, 5, hbColor);
}

// ============================================================
// Analog speedometer dial
// ============================================================

void LCDRenderer::drawAnalogSpeedometer(float speed, float maxSpeed) {
    int cx = DIAL_CENTER_X, cy = DIAL_CENTER_Y, r = DIAL_RADIUS;
    fillCircle(cx, cy, r, TFT_DARKGREY);
    drawCircle(cx, cy, r, TFT_GREY);
    int color = speedoColor(speed, maxSpeed);
    drawScaleArc(cx, cy, r - 10, 210.0f, 330.0f, 0.0f, maxSpeed, speed, color);

    int ticks[] = {0,20,40,60,80,100,120,140,160,180,200,220,240,260};
    int tickCount = sizeof(ticks) / sizeof(ticks[0]);
    drawTickMarks(cx, cy, r - 28, ticks, tickCount);

    float needleAngle = 210.0f + (330.0f - 210.0f) * (speed / maxSpeed);
    needleAngle = (needleAngle < 210.0f) ? 210.0f : (needleAngle > 330.0f) ? 330.0f : needleAngle;
    drawNeedle(cx, cy, r - 35, needleAngle, TFT_RED);
    fillCircle(cx, cy, 6, TFT_RED);
}

void LCDRenderer::drawNeedle(int cx, int cy, int r, float angleDeg, int color) {
    float rad = angleDeg * PI / 180.0f;
    int nx1 = cx + (r - 35) * cos(rad), ny1 = cy + (r - 35) * sin(rad);
    int nx2 = cx + (r - 5) * cos(rad), ny2 = cy + (r - 5) * sin(rad);
    drawLine(nx1, ny1, nx2, ny2, color);
}

void LCDRenderer::drawTickMarks(int cx, int cy, int r, const int* ticks, int tickCount) {
    for (int i = 0; i < tickCount; i++) {
        float angle = 210.0f + (330.0f - 210.0f) * ((float)ticks[i] / 260.0f);
        float rad = angle * PI / 180.0f;
        int tx1 = cx + (r - 5) * cos(rad), ty1 = cy + (r - 5) * sin(rad);
        int tx2 = cx + (r - 18) * cos(rad), ty2 = cy + (r - 18) * sin(rad);
        drawLine(tx1, ty1, tx2, ty2, TFT_WHITE);
    }
}

// ============================================================
// Digital speed overlay
// ============================================================

void LCDRenderer::drawDigitalSpeed(float speed) {
    int x = SPEED_DIGITAL_X - 30, y = SPEED_DIGITAL_Y - 10;
    int w = 60, h = 20;
    fillRect(x, y, w, h, TFT_BLACK);
    drawRect(x, y, w, h, TFT_WHITE);
}

void LCDRenderer::drawRect(int x, int y, int w, int h, int color) {
    drawLine(x, y, x + w, y, color);
    drawLine(x + w, y, x + w, y + h, color);
    drawLine(x + w, y + h, x, y + h, color);
    drawLine(x, y + h, x, y, color);
}

// ============================================================
// Tachometer bar graph
// ============================================================

void LCDRenderer::drawTachBar(float rpm, float maxRpm) {
    int x = TACH_BAR_X, y = TACH_BAR_Y;
    int w = TACH_BAR_W, h = TACH_BAR_H;
    float fill = mapClamp(rpm, 0.0f, maxRpm, 0.0f, 1.0f);
    int fillW = (int)(w * fill);
    fillRect(x, y, w, h, TFT_DARKGREY);
    fillRect(x, y, fillW, h, tachColor(rpm, maxRpm));
    drawRect(x, y, w, h, TFT_WHITE);
    int redlineX = x + (int)(w * mapClamp(7000.0f, 0.0f, maxRpm, 0.0f, 1.0f));
    fillRect(redlineX, y - 2, 2, h + 4, TFT_RED);
}

// ============================================================
// Mini gauge (horizontal bar)
// ============================================================

void LCDRenderer::drawMiniGauge(int x, int y, int w, int h, float value,
                                 const char* label, const char* unit) {
    fillRect(x, y, w, h, TFT_DARKGREY);
    int fillW = (int)(w * mapClamp(value, 0.0f, 1.0f, 0.0f, 1.0f));
    uint16_t color = TFT_GREEN;
    if (strcmp(label, "TEMP") == 0) {
        color = (value > 0.8f) ? TFT_RED : TFT_YELLOW;
    } else if (strcmp(label, "FUEL") == 0) {
        color = (value < 0.2f) ? TFT_RED : TFT_CYAN;
    } else if (strcmp(label, "BATT") == 0) {
        color = (value > 0.8f || value < 0.3f) ? TFT_RED : TFT_GREEN;
    }
    fillRect(x, y, fillW, h, color);
    drawRect(x, y, w, h, TFT_GRAY);
}

// ============================================================
// Scale arc
// ============================================================

void LCDRenderer::drawScaleArc(int cx, int cy, int r,
                                float startDeg, float endDeg,
                                float minVal, float maxVal, float value,
                                int color) {
    float t = mapClamp(value, minVal, maxVal, 0.0f, 1.0f);
    float valueAngle = startDeg + t * (endDeg - startDeg);
    drawArc(cx, cy, r, startDeg, endDeg, TFT_DARKGREY);
    drawArc(cx, cy, r, startDeg, valueAngle, color);
}

// ============================================================
// Color helpers
// ============================================================

uint16_t LCDRenderer::speedoColor(float speed, float maxSpeed) {
    float ratio = speed / maxSpeed;
    if (ratio > 0.9f) return TFT_RED;
    if (ratio > 0.7f) return TFT_ORANGE;
    return TFT_GREEN;
}
uint16_t LCDRenderer::tachColor(float rpm, float maxRpm) {
    float ratio = rpm / maxRpm;
    if (ratio > 0.9f) return TFT_RED;
    if (ratio > 0.75f) return TFT_YELLOW;
    return TFT_GREEN;
}
uint16_t LCDRenderer::fuelColor(float level) {
    return (level < 0.2f) ? TFT_RED : TFT_CYAN;
}
uint16_t LCDRenderer::tempColor(float celsius) {
    if (celsius > 110.0f) return TFT_RED;
    if (celsius > 100.0f) return TFT_ORANGE;
    return TFT_BLUE;
}
