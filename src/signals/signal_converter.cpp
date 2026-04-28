#include "signals/signal_converter.h"

// ============================================================
// SignalConverter implementation
// ============================================================

void SignalConverter::setVssPulsesPerKm(double pulses) {
    _vssPulsesPerKm = pulses;
}

void SignalConverter::setTachPulsesPerRev(double pulses) {
    _tachPulsesPerRev = pulses;
}

// --- Speed: pulses per unit time -> km/h ---
double SignalConverter::convertSpeed(uint32_t pulseCount, unsigned long windowMs) {
    if (pulseCount == 0 || windowMs == 0) return 0.0;

     // Frequency in Hz (pulses per second)
    double freq = (double)pulseCount / ((double)windowMs / 1000.0);

     // km/h = frequency / pulses_per_km
    return freq / _vssPulsesPerKm;
}

// --- RPM: ignition pulses per unit time -> RPM ---
double SignalConverter::convertRPM(uint32_t pulseCount, unsigned long windowMs) {
    if (pulseCount == 0 || windowMs == 0) return 0.0;

     // Frequency in Hz
    double freq = (double)pulseCount / ((double)windowMs / 1000.0);

     // RPM = (freq / pulses_per_rev) * 60
    return (freq / _tachPulsesPerRev) * 60.0;
}
