// TFT_eSPI User_Setup.h
// 3.5" ILI9341 TFT LCD — 320x480 (ILI9341_2 variant)
// Pin mappings for ESP32 DevKit connected via SPI

#include <Arduino.h>

// --- TFT driver ---
#define ILI9341_2_DRIVER

// --- TFT resolution ---
#define TFT_WIDTH  320
#define TFT_HEIGHT 480

// --- TFT pin assignments ---
#define TFT_MOSI  23
#define TFT_SCLK  18
#define TFT_CS     4
#define TFT_DC    15
#define TFT_RST    2

// --- Touch screen (if applicable — not used for this project) ---
#define TOUCH_CS -1

// --- Backlight ---
#define TFT_BL       0   // No backlight pin (set in platformio.ini instead)
#define TFT_BACKLIGHT_ON HIGH

// --- SPI frequency ---
#define TFT_SPI_FREQ 40000000

// --- ESP32 SPI pins (default VSPI — no need to change) ---
// MOSI = GPIO23, MISO = GPIO19, SCLK = GPIO18, CS = GPIO5 (default)

// --- Color depth ---
#define TFT_INVERSION_ON

// --- Gamma curve ---
#define TFT_GAMMA1 1.0
#define TFT_GAMMA2 1.0

// --- Text defaults ---
#define TEXT_WIDTH            1
#define TEXT_HEIGHT          1
#define SMOOTH_FONT          0
