#pragma once

#include <cstdint>
#include <thread>
#include <atomic>
#include <functional>
#include <vector>

// ============================================================
// PulseGenerator — generates synthetic pulses on a GPIO pin
// using PWM or direct sysfs toggling.
// ============================================================

class PulseGenerator {
public:
    PulseGenerator();
     ~PulseGenerator();

       // Initialize — exports GPIO and configures as PWM output
    bool begin(int pin, int pwmChannel = -1);

       // Set pulse frequency (Hz) — 0 = stop
    void setFrequency(float hz);

       // Start/stop generation
    void start();
    void stop();
    bool isRunning() const { return _running; }

       // Get current frequency
    float getFrequency() const { return _targetHz; }

private:
    int _pin = -1;
    int _pwmChannel = -1;
    std::atomic<bool> _running{false};
    std::atomic<float> _targetHz{0.0f};
    std::thread _worker;

       // Worker thread — generates pulses at target frequency
    void worker();

       // Toggle pin high/low via sysfs
    void togglePin();
};

// ============================================================
// TestScenario — defines a sequence of pulse parameters
// ============================================================

struct TestStep {
    float speedKmh;        // target speed
    float rpm;             // target RPM
    float fuelLevel;       // 0.0-1.0
    float coolantC;        // temperature
    float batteryV;        // voltage
    unsigned long durationMs; // how long to hold this step
};

class TestScenario {
public:
    void addStep(float speed, float rpm, float fuel, float temp, float batt, unsigned long ms);

       // Get next step and advance cursor
    bool next(TestStep& step);

       // Reset to beginning
    void reset();

       // Check if scenario is complete
    bool isComplete() const { return _index >= _steps.size(); }

    size_t size() const { return _steps.size(); }

private:
    std::vector<TestStep> _steps;
    size_t _index = 0;
};
