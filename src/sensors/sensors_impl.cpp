#include "sensors/sensors.h"
#include <math.h>
#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <sys/ioctl.h>
#include <cstdio>

// ============================================================
// MCP3008ADC implementation
// ============================================================

bool MCP3008ADC::begin(int spiFd, int csPin) {
    _spiFd = spiFd;
    _csPin = csPin;
    return _spiFd >= 0;
}

int MCP3008ADC::readChannelRaw(int channel) {
    if (channel < 0 || channel > 7 || _spiFd < 0) return 0;

     // Build the command: [CS low][CMD=0x18][CH bits][START=1][DON'T CARE=0][D9..D0 pad]
    uint8_t tx[3] = { 0x18, (uint8_t)((0x80 | (channel << 4)) & 0xFF), 0x00 };
    uint8_t rx[3] = { 0, 0, 0 };

    struct spi_ioc_transfer tr = {};
    tr.tx_buf = (uintptr_t)tx;
    tr.rx_buf = (uintptr_t)rx;
    tr.len = 3;
    tr.cs_change = 1;  // Toggle CS between transfer

    if (ioctl(_spiFd, SPI_IOC_MESSAGE(1), &tr) < 0) return 0;

     // Mask out the latency bits and return 10-bit value
    return (rx[1] & 3) << 8 | rx[2];
}

int MCP3008ADC::readSingleEnded(int channel) {
    return readChannelRaw(channel);
}

// ============================================================
// Sensors implementation
// ============================================================

bool Sensors::begin(int fuelChannel, int tempChannel, int battChannel) {
    _fuelCh = fuelChannel;
    _tempCh = tempChannel;
    _battCh = battChannel;
    return true;
}

int Sensors::readRaw(int channel) {
     // Average multiple samples for stability (MCP3008 is slower than ESP32 ADC)
    const int SAMPLES = 8;
    int sum = 0;
    for (int i = 0; i < SAMPLES; i++) {
        sum += _adc.readSingleEnded(channel);
         // MCP3008 needs small delay between conversions
        usleep(100);
     }
    return sum / SAMPLES;
}

double Sensors::readVoltage(int adcPin) {
     // adcPin here is the MCP3008 channel, not a GPIO pin
    return (double)readRaw(adcPin) * ADC_REF / ADC_MAX;
}

double Sensors::readFuelLevel(int adcPin) {
    double v = readVoltage(adcPin);
     // Fuel sender: full = ~10 ohm, empty = ~200 ohm
     // Voltage divider: V_adc = V_ref * R_sender / (R_series + R_sender)
     // R_sender = (V_ref * R_series / V_adc) - R_series
    double r = (ADC_REF * 10000.0 / v) - 10000.0;
    r = (r < 1.0) ? 1.0 : r;   // Prevent divide-by-zero

     // Map resistance to 0.0 (empty) -> 1.0 (full)
    if (r >= FUEL_SENDER_R_EMPTY) return 0.0;
    if (r <= FUEL_SENDER_R_FULL)  return 1.0;
    return (FUEL_SENDER_R_EMPTY - r) / (FUEL_SENDER_R_EMPTY - FUEL_SENDER_R_FULL);
}

double Sensors::readCoolantTemp(int adcPin) {
     // Fixed 10K pull-up (matches thermistor nominal)
    double v = readVoltage(adcPin);
    if (v <= 0.0 || v >= ADC_REF) return -273.15;   // Error: open circuit

     // Voltage divider -> thermistor resistance
    double rThermistor = (ADC_REF * 10000.0 / v) - 10000.0;
    rThermistor = (rThermistor < 1.0) ? 1.0 : rThermistor;

     // Steinhart-Hart: 1/T = 1/T0 + (1/B) * ln(R/R0)
    double t = thermistorToCelsius(rThermistor);
    return (t < -50.0 || t > 200.0) ? -273.15 : t;   // Sanity check
}

double Sensors::thermistorToCelsius(double rOhms) const {
    double rRatio = rOhms / THERMISTOR_NOMINAL;
    double tempK = 1.0 / (1.0 / THERMISTOR_NOM_TEMP + log(rRatio) / THERMISTOR_B);
    return tempK - 273.15;   // Convert to Celsius
}

double Sensors::readBatteryVoltage(int adcPin) {
    double v = readVoltage(adcPin);
     // Un-apply the voltage divider: V_car = V_pi / ratio
    return v / VDIV_RATIO;
}

double Sensors::fuelResistanceToLevel(double rOhms) const {
    if (rOhms >= FUEL_SENDER_R_EMPTY) return 0.0;
    if (rOhms <= FUEL_SENDER_R_FULL)  return 1.0;
    return (FUEL_SENDER_R_EMPTY - rOhms) / (FUEL_SENDER_R_EMPTY - FUEL_SENDER_R_FULL);
}
