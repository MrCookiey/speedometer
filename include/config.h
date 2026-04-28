// Hardware pin assignments — ESP32-S3-DevKitC-1

#include <cstdint>

// ESP32-S3: All GPIO support external interrupts
constexpr int PIN_VSS = 33;       // GPIO 33 — EXT_INT0 — speed pulse input
constexpr int PIN_RPM = 43;       // GPIO 43 — EXT_INT1 — tach pulse input

// GPIO for TFT LCD (HSPI bus)
constexpr int PIN_TFT_CS       = 5;     // GPIO 5 — HSPI_CS (SPI chip select)
constexpr int PIN_TFT_SCLK = 6;     // GPIO 6 — HSPI_CLK (SPI clock)
constexpr int PIN_TFT_MOSI = 7;     // GPIO 7 — HSPI_MOSI (SPI data in)
constexpr int PIN_TFT_DC       = 44; // GPIO 44 — Data/Command select
constexpr int PIN_TFT_RST      = 42; // GPIO 42 — Reset

// Status LED (built-in on DevKitC)
constexpr int PIN_STATUS_LED = 11; // GPIO 11 — built-in LED

// UART for Pi 5 communication (if dual-board)
constexpr int PIN_UART_TX = 1;      // GPIO 1 — UART1 TX -> Pi RX
constexpr int PIN_UART_RX = 2;      // GPIO 2 — UART1 RX <- Pi TX

// ADC channels (built-in 12-bit ADC on ESP32-S3, no MCP3008 needed)
constexpr int CH_FUEL_ADC      = 37; // ADC1_CH3 — fuel level sender
constexpr int CH_TEMP_ADC      = 36; // ADC1_CH2 — coolant temp thermistor
constexpr int CH_BATT_ADC      = 39; // ADC1_CH5 — battery voltage divider

// Confirm with factory service manual before final deployment.
constexpr double VSS_PULSES_PER_KM = 4000.0;

// Tach: 1 ignition pulse per firing event per cylinder per cycle.
// 6-cylinder 2JZ-GE: 6/2 = 3 ignition pulses per crank revolution
constexpr double TACH_PULSES_PER_REV = 3.0;

// ============================================================
// Display — 320x480 TFT LCD (portrait, tall dial in center)
// ============================================================

constexpr int DISPLAY_W = 320;
constexpr int DISPLAY_H = 480;
constexpr int DIAL_CENTER_X = DISPLAY_W / 2;
constexpr int DIAL_CENTER_Y = 160;
constexpr int DIAL_RADIUS   = 120;

// Digital speed overlay position
constexpr int SPEED_DIGITAL_X = DISPLAY_W / 2;
constexpr int SPEED_DIGITAL_Y = DIAL_CENTER_Y + 50;

// Max speed for the gauge arc (km/h)
constexpr double SPEEDOMETER_MAX = 260.0;

// Tach bar dimensions
constexpr int TACH_BAR_X    = 20;
constexpr int TACH_BAR_Y    = 370;
constexpr int TACH_BAR_W    = 280;
constexpr int TACH_BAR_H    = 20;
constexpr double TACHOMETER_MAX = 8000.0;   // RPM

// ============================================================
// Signal processing timing
// ============================================================

constexpr unsigned long SIGNAL_SAMPLE_MS = 100;    // 10 Hz measurement window
constexpr unsigned long LCD_UPDATE_MS     = 50;     // ~20 Hz display refresh
constexpr unsigned long ADC_SAMPLE_MS     = 200;    // Slower ADC polling

// ============================================================
// Safety thresholds
// ============================================================

constexpr double COOLANT_NORMAL_MIN = 80.0;    // Celsius
constexpr double COOLANT_NORMAL_MAX = 105.0;
constexpr double FUEL_NORMAL_MIN    = 0.15;     // fraction (15%)
constexpr double OIL_MIN_PRESSURE   = 10.0;     // PSI

// ============================================================
// MCP3008 ADC configuration
// ============================================================

constexpr int ADC_BITS       = 10;
constexpr double ADC_REF     = 3.3;    // Pi 3.3V reference
constexpr double ADC_MAX     = 1023.0; // 2^10 - 1

// Thermistor (NTC 10K B4791)
constexpr double THERMISTOR_NOMINAL = 10000.0;   // Ohms at 25C
constexpr double THERMISTOR_B        = 4290.0;    // B constant
constexpr double THERMISTOR_NOM_TEMP = 298.15;    // 25C in Kelvin
constexpr double THERMISTOR_SERIES_R   = 10000.0; // 10K pull-up

// Voltage divider (battery monitoring)
// Typical: 20K top / 10K bottom -> V_PI = V_car * 10/(20+10) = V_car * 0.333
constexpr double VDIV_TOP_R        = 20000.0;
constexpr double VDIV_BOTTOM_R     = 10000.0;
constexpr double VDIV_RATIO        = VDIV_BOTTOM_R / (VDIV_TOP_R + VDIV_BOTTOM_R);

// Fuel sender (resistance vs. position)
// ~10 ohms (full) to ~200 ohms (empty)
constexpr double FUEL_SENDER_R_FULL = 10.0;
constexpr double FUEL_SENDER_R_EMPTY = 200.0;

// ============================================================
// Utility
// ============================================================

inline double mapClamp(double val, double inMin, double inMax, double outMin, double outMax) {
    if (inMax == inMin) return outMin;
    double t = (val - inMin) / (inMax - inMin);
    t = (t < 0.0) ? 0.0 : (t > 1.0) ? 1.0 : t;
    return outMin + t * (outMax - outMin);
}

// ============================================================
// SPI helpers for ILI9341 TFT LCD
// ============================================================

// Command bytes
constexpr uint8_t ILI_CMD_SWRESET  = 0x01;  // Software reset
constexpr uint8_t ILI_CMD_SLPOUT   = 0x11;  // Sleep out
constexpr uint8_t ILI_CMD_PORCTRL  = 0xB2;  // Power control 3
constexpr uint8_t ILI_CMD_GCTRL     = 0xB7;  // Gate control
constexpr uint8_t ILI_CMD_CTSLCTRL = 0xB6;  // Source control
constexpr uint8_t ILI_CMD_PWRCTRL1 = 0xC0;  // Power control 1
constexpr uint8_t ILI_CMD_PWRCTRL2 = 0xC1;  // Power control 2
constexpr uint8_t ILI_CMD_VMCTRL1  = 0xC5;  // VCOM control
constexpr uint8_t ILI_CMD_VMCTRL2  = 0xC7;  // VCOM control 2
constexpr uint8_t ILI_CMD_MADCTRL  = 0x36;  // Memory access control
constexpr uint8_t ILI_CMD_PIXFMT   = 0x3A;  // Pixel format
constexpr uint8_t ILI_CMD_DISPON   = 0x29;  // Display on
constexpr uint8_t ILI_CMD_CASET    = 0x2A;  // Column address set
constexpr uint8_t ILI_CMD_RASET    = 0x2B;  // Row address set
constexpr uint8_t ILI_CMD_RAMWR    = 0x2C;  // Memory write

// Color macros (16-bit RGB565)
#define TFT_BLACK       0x0000
#define TFT_WHITE       0xFFFF
#define TFT_RED         0xF800
#define TFT_GREEN       0x0400
#define TFT_YELLOW      0xFFE0
#define TFT_ORANGE      0xFDA0
#define TFT_CYAN        0x07FF
#define TFT_BLUE        0x001F
#define TFT_DARKGREY    0x7BEF
#define TFT_GRAY        0x7BEF
