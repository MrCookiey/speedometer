#pragma once

#include <cstdint>

// ============================================================
// SignalConverter — converts raw pulse counts to physical units
// ============================================================
class SignalConverter {
public:
    void setVssPulsesPerKm(double pulses);
    void setTachPulsesPerRev(double pulses);

      // Must be called with the pulse count from the last window_ms interval
      // Returns speed in km/h (0.0 if no pulses detected)
    double convertSpeed(uint32_t pulseCount, unsigned long windowMs);

      // Returns RPM (0.0 if no pulses detected)
    double convertRPM(uint32_t pulseCount, unsigned long windowMs);

      // Get current scaling factors (useful for diagnostics)
    double getVssPulsesPerKm() const { return _vssPulsesPerKm; }
    double getTachPulsesPerRev() const { return _tachPulsesPerRev; }

private:
    double _vssPulsesPerKm = 4000.0;
    double _tachPulsesPerRev = 3.0;
};
