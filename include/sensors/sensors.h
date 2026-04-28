#pragma once

#include <cstdint>

// ============================================================
// MCP3008 ADC wrapper — SPI-based 10-bit ADC
// Protocol: [CS low][CMD][CH bits][START][1|DON'T CARE][D9...D0][D9...D0][CS high]
// Response: [latency gap][D9...D0][D9...D0]
// ============================================================
class MCP3008ADC {
public:
      // Initialize SPI for MCP3008 communication
    bool begin(int spiFd, int csPin);

      // Read single-ended value from channel 0-7 (returns 0-1023)
    int readSingleEnded(int channel);

private:
    int _spiFd = -1;
    int _csPin = -1;

      // Send command byte, channel bits, then read back two bytes of data
    int readChannelRaw(int channel);
};

// ============================================================
// Sensors — wraps ADC reads for different sensor types
// ============================================================

class Sensors {
public:
      // Initialize ADC and GPIO pins
    bool begin(int fuelChannel, int tempChannel, int battChannel);

      // Read fuel sender resistance -> normalized 0.0-1.0
    double readFuelLevel(int channel);

      // Read NTC thermistor -> Celsius
    double readCoolantTemp(int channel);

      // Read battery voltage via voltage divider
    double readBatteryVoltage(int channel);

      // Read raw ADC value (0-1023 for MCP3008)
    int readRaw(int channel);

private:
    MCP3008ADC _adc;
    int _fuelCh;
    int _tempCh;
    int _battCh;

      // Steinhart-Hart approximation for NTC thermistor
    double thermistorToCelsius(double rOhms) const;

      // Fuel sender: resistance -> fraction
    double fuelResistanceToLevel(double rOhms) const;
};
