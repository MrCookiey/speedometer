#include "display/lcd_renderer.h"
#include "config.h"
#include <math.h>

#ifndef PI
#define PI 3.14159265358979323846
#endif

#define TWO_PI (PI * 2.0)

// ============================================================
// Drawing primitives
// ============================================================

void LCDRenderer::drawLine(int x1, int y1, int x2, int y2, int color) {
    int dx = abs(x2 - x1), dy = abs(y2 - y1);
    int sx = x1 < x2 ? 1 : -1, sy = y1 < y2 ? 1 : -1;
    int err = dx - dy;
    while (true) {
        fillCircle(x1, y1, 1, color);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 < dx) { err += dx; y1 += sy; }
    }
}

void LCDRenderer::drawCircle(int cx, int cy, int r, int color) {
    int x = r, y = 0, decision = 1 - r;
    while (y <= x) {
        fillCircle(cx + x, cy + y, 1, color);
        fillCircle(cx + y, cy + x, 1, color);
        fillCircle(cx - y, cy + x, 1, color);
        fillCircle(cx - x, cy + y, 1, color);
        fillCircle(cx - x, cy - y, 1, color);
        fillCircle(cx - y, cy - x, 1, color);
        fillCircle(cx + y, cy - x, 1, color);
        fillCircle(cx + x, cy - y, 1, color);
        y++;
        if (decision < 0) { decision += 2 * y + 1; }
        else { x--; decision += 2 * (y - x) + 1; }
    }
}

void LCDRenderer::fillCircle(int cx, int cy, int r, int color) {
    if (r <= 0) return;
    if (r == 1) {
        if (cx >= 0 && cx < DISPLAY_W && cy >= 0 && cy < DISPLAY_H)
            fillRect(cx, cy, 1, 1, color);
        return;
    }
    int x = r, y = 0, decision = 1 - r;
    while (y <= x) {
        for (int dx = -x; dx <= x; dx++) {
            if (cx + dx >= 0 && cx + dx < DISPLAY_W) {
                fillRect(cx + dx, cy - y, 1, 1, color);
                if (y != 0) fillRect(cx + dx, cy + y, 1, 1, color);
            }
        }
        y++;
        if (decision < 0) { decision += 2 * y + 1; }
        else { x--; decision += 2 * (y - x) + 1; }
    }
}

void LCDRenderer::drawArc(int cx, int cy, int r, float startDeg, float endDeg, int color) {
    float startRad = startDeg * PI / 180.0f;
    float endRad = endDeg * PI / 180.0f;
    float step = 0.5f;
    float angle = startRad;
    int prevX = cx + r * cos(angle), prevY = cy + r * sin(angle);
    while (angle <= endRad + 0.01f) {
        int x = cx + r * cos(angle), y = cy + r * sin(angle);
        drawLine(prevX, prevY, x, y, color);
        prevX = x; prevY = y;
        angle += step * PI / 180.0f;
    }
}

// ============================================================
// Text rendering (5x7 bitmap font)
// ============================================================

static const uint8_t font5x7[][5] = {
     {0x00,0x00,0x00,0x00,0x00}, // space
     {0x00,0x00,0x5F,0x00,0x00}, // !
     {0x00,0x07,0x00,0x07,0x00}, // "
     {0x14,0x7F,0x14,0x7F,0x14}, // #
     {0x14,0x2B,0x2B,0x14,0x7F}, // $
     {0x2B,0x2B,0x4E,0x5B,0x2B}, // %
     {0x3E,0x41,0x5D,0x55,0x1B}, // &
     {0x00,0x00,0x07,0x00,0x00}, // '
     {0x0E,0x11,0x23,0x41,0x00}, // (
     {0x00,0x41,0x23,0x11,0x0E}, // )
     {0x00,0x14,0x07,0x14,0x07}, // *
     {0x00,0x08,0x3E,0x3E,0x08}, // +
     {0x00,0x00,0x00,0x1E,0x00}, // ,
     {0x00,0x08,0x08,0x08,0x08}, // -
     {0x00,0x00,0x00,0x1E,0x00}, // .
     {0x00,0x08,0x30,0x10,0x00}, // /
     {0x0E,0x15,0x23,0x45,0x3E}, // 0
     {0x00,0x00,0x49,0x7F,0x00}, // 1
     {0x1C,0x2A,0x49,0x49,0x00}, // 2
     {0x3E,0x49,0x49,0x49,0x00}, // 3
     {0x08,0x14,0x22,0x41,0x00}, // 4
     {0x72,0x49,0x49,0x49,0x36}, // 5
     {0x3E,0x41,0x49,0x49,0x00}, // 6
     {0x1F,0x11,0x21,0x41,0x00}, // 7
     {0x3E,0x49,0x49,0x49,0x3E}, // 8
     {0x3E,0x49,0x49,0x49,0x00}, // 9
     {0x00,0x00,0x7E,0x00,0x00}, // :
     {0x00,0x08,0x08,0x08,0x7E}, // ;
     {0x00,0x0A,0x15,0x23,0x41}, // <
     {0x00,0x14,0x14,0x14,0x14}, // =
     {0x00,0x41,0x23,0x15,0x0A}, // >
     {0x08,0x08,0x3E,0x08,0x08}, // ?
     {0x00,0x7C,0x15,0x15,0x7C}, // @
     {0x7F,0x49,0x49,0x49,0x00}, // A
     {0x3E,0x49,0x49,0x49,0x00}, // B
     {0x7C,0x08,0x08,0x08,0x7C}, // C
     {0x7F,0x41,0x41,0x41,0x00}, // D
     {0x7F,0x49,0x49,0x49,0x00}, // E
     {0x7F,0x49,0x49,0x49,0x00}, // F
     {0x7C,0x08,0x08,0x48,0x7C}, // G
     {0x7F,0x08,0x08,0x08,0x7F}, // H
     {0x00,0x00,0x7F,0x00,0x00}, // I
     {0x00,0x08,0x08,0x48,0x7F}, // J
     {0x7F,0x08,0x14,0x22,0x41}, // K
     {0x7F,0x40,0x40,0x40,0x00}, // L
     {0x7F,0x02,0x0C,0x02,0x7F}, // M
     {0x7F,0x04,0x08,0x10,0x7F}, // N
     {0x3E,0x41,0x41,0x41,0x3E}, // O
     {0x7F,0x49,0x49,0x49,0x00}, // P
     {0x3E,0x41,0x49,0x49,0x3F}, // Q
     {0x7F,0x49,0x49,0x49,0x00}, // R
     {0x7C,0x08,0x08,0x08,0x7C}, // S
     {0x00,0x00,0x7F,0x00,0x00}, // T
     {0x00,0x08,0x08,0x08,0x7F}, // U
     {0x00,0x08,0x14,0x22,0x41}, // V
     {0x7F,0x08,0x08,0x08,0x7F}, // W
     {0x00,0x41,0x22,0x14,0x08}, // X
     {0x00,0x08,0x14,0x22,0x08}, // Y
     {0x00,0x00,0x00,0x00,0x00}, // extended space
};

static inline bool isDigit(char c) { return c >= '0' && c <= '9'; }
static inline bool isUpper(char c) { return c >= 'A' && c <= 'Z'; }

static int charIndex(char c) {
    if (isDigit(c)) return (c - '0') + 10;
    if (isUpper(c)) return (c - 'A');
    if (c == '.' || c == '-' || c == ' ') return 30 + (c == '.' ? 0 : (c == '-' ? 1 : 2));
    return -1;
}

void LCDRenderer::drawText(int x, int y, const char* text, int color) {
    int cx = x;
    while (*text) {
        int idx = charIndex(*text);
        if (idx >= 0 && idx < 37) {
            for (int col = 0; col < 5; col++) {
                uint8_t pattern = font5x7[idx][col];
                for (int bit = 0; bit < 7; bit++) {
                    if (pattern & (1 << (6 - bit))) {
                        if (cx + col < DISPLAY_W && y + bit < DISPLAY_H)
                            fillRect(cx + col, y + bit, 1, 1, color);
                    }
                }
            }
        }
        cx += 6;
        text++;
    }
}
