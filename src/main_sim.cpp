// ============================================================
// TestHarness — simulated hardware for macOS development
// Runs on any platform, simulates GPIO, SPI, and sensors
// ============================================================

#include <iostream>
#include <thread>
#include <atomic>
#include <cmath>
#include <vector>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <mutex>
#include <map>
#include <cstdint>
#include <functional>
#include <random>
#include <signal.h>
#include <sys/time.h>
#include <unistd.h>

#include "config.h"
#include "signals/signal_converter.h"
#include "display/lcd_renderer.h"

// ============================================================
// Simulated GPIO — generates pulses on virtual pins
// ============================================================
class SimulatedGPIO {
public:
    struct PulseConfig {
        float frequency_hz = 0.0f;
        float duty_cycle = 0.5f;
    };

    void setPulse(int pin, const PulseConfig& cfg) {
        std::lock_guard<std::mutex> lock(_mtx);
        _pulses[pin] = cfg;
        _running[pin] = cfg.frequency_hz > 0.0f;
    }

    bool isHigh(int pin) {
        std::lock_guard<std::mutex> lock(_mtx);
        if (!_running[pin]) return false;
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(now - _start[pin]).count();
        float period = 1000000.0f / _pulses[pin].frequency_hz;
        float onTime = period * _pulses[pin].duty_cycle;
        return (elapsed - fmod(elapsed, period)) < onTime;
    }

    void start() {
        for (auto& [pin, running] : _running) {
            if (running) _start[pin] = std::chrono::steady_clock::now();
        }
    }

    void stop() {
        for (auto& [pin, running] : _running) {
            running = false;
        }
    }

private:
    std::mutex _mtx;
    std::map<int, PulseConfig> _pulses;
    std::map<int, bool> _running;
    std::map<int, std::chrono::steady_clock::time_point> _start;
};

// ============================================================
// Simulated ADC — generates sensor readings with noise
// ============================================================
class SimulatedADC {
public:
    void setScenario(const GaugeState& state) {
        _target = state;
    }

    int readFuel() {
        return simulateADC(_target.fuelLevel, 0.02f);
    }

    int readTemp() {
        // Map temp (40-120C) to ADC range
        float t = mapClamp(_target.coolantC, 40.0, 120.0, 0.0, 1.0);
        return simulateADC(t, 0.01f);
    }

    int readBattery() {
        return simulateADC(mapClamp(_target.batteryV, 10.0, 15.0, 0.0, 1.0), 0.01f);
    }

private:
    GaugeState _target;
    std::mt19937 _rng{42};

    int simulateADC(float value, float noise) {
        std::normal_distribution<float> dist(0.0f, noise);
        float v = value + dist(_rng);
        v = std::max(0.0f, std::min(1.0f, v));
        return (int)(v * 1023.0f);
    }
};

// ============================================================
// Terminal Gauge Renderer — ASCII art display
// ============================================================
class TerminalRenderer {
public:
    void render(const GaugeState& state) {
        std::cout << "\033[2J\033[H"; // Clear screen

        // Title
        std::cout << "\033[1;36m  ╔══════════════════════════════════════════╗\033[0m\n";
        std::cout << "\033[1;36m  ║     IS300 SPEEDOMETER TEST HARNESS       ║\033[0m\n";
        std::cout << "\033[1;36m  ╚══════════════════════════════════════════╝\033[0m\n\n";

        // Speedometer dial (simplified)
        renderSpeedometer(state.speedKmh);

        // Digital speed
        std::cout << "\033[1;37m  " << std::setw(6) << std::fixed << std::setprecision(0) << state.speedKmh
                  << " km/h\033[0m\n";

        // Tachometer bar
        renderTachBar(state.rpm);

        // Mini gauges
        renderMiniGauges(state);

        // Diagnostics
        std::cout << "\n\033[2;37m";
        std::cout << "  VSS: " << std::fixed << std::setprecision(1) << state.speedKmh << " km/h"
                  << " | RPM: " << std::fixed << std::setprecision(0) << state.rpm
                  << " | Fuel: " << std::fixed << std::setprecision(0) << (state.fuelLevel * 100) << "%"
                  << " | Temp: " << std::fixed << std::setprecision(1) << state.coolantC << "C"
                  << " | Batt: " << std::fixed << std::setprecision(1) << state.batteryV << "V";
        std::cout << "\033[0m\n";

        // Controls
        std::cout << "\n\033[2;33m  Controls: s<speed> r<rpm> f<fuel> t<temp> b<voltage> q<quit>\033[0m\n";
    }

private:
    void renderSpeedometer(float speed) {
        int maxSpeed = SPEEDOMETER_MAX;
        float pct = std::min(speed / maxSpeed, 1.0f);

        // Color
        int color = 32; // green
        if (pct > 0.75f) color = 33; // yellow
        if (pct > 0.9f) color = 31; // red

        std::cout << "\033[" << color << "m";

        // Draw arc representation
        int arcWidth = 40;
        int filled = (int)(arcWidth * pct);

        std::cout << "  ";
        for (int i = 0; i < arcWidth; i++) {
            if (i < filled) {
                if (color == 31) std::cout << "\033[1;31m█\033[0;31m";
                else if (color == 33) std::cout << "\033[1;33m█\033[0;33m";
                else std::cout << "\033[1;32m█\033[0;32m";
            } else {
                std::cout << "\033[2;37m░\033[0m";
            }
        }
        std::cout << "\033[0m\n";

        // Needle indicator
        std::cout << "  ";
        for (int i = 0; i < arcWidth; i++) {
            if (i == filled - 1) std::cout << "\033[1;31m▲\033[0m";
            else if (i < filled) std::cout << " ";
            else std::cout << " ";
        }
        std::cout << "\n";
    }

    void renderTachBar(float rpm) {
        int maxRPM = TACHOMETER_MAX;
        float pct = std::min(rpm / maxRPM, 1.0f);

        int color = 32;
        if (pct > 0.75f) color = 33;
        if (pct > 0.9f) color = 31;

        std::cout << "\033[" << color << "m";
        int barWidth = 40;
        int filled = (int)(barWidth * pct);

        std::cout << "  TACH ";
        for (int i = 0; i < barWidth; i++) {
            if (i < filled) {
                if (color == 31) std::cout << "\033[1;31m█\033[0;31m";
                else if (color == 33) std::cout << "\033[1;33m█\033[0;33m";
                else std::cout << "\033[1;32m█\033[0;32m";
            } else {
                std::cout << "\033[2;37m░\033[0m";
            }
        }
        std::cout << "\033[0m\n";
    }

    void renderMiniGauges(const GaugeState& state) {
        std::cout << "\n  \033[1;37m┌──────────┬──────────┬──────────┐\033[0m\n";

        // Fuel
        int fuelColor = state.fuelLevel > 0.2f ? 32 : 31;
        std::cout << "  \033[" << fuelColor << "m";
        renderMiniBar("FUEL", state.fuelLevel, 10);
        std::cout << "\033[0m";

        // Temp
        int tempPct = mapClamp(state.coolantC, 40.0, 120.0, 0.0, 1.0);
        int tempColor = 32;
        if (state.coolantC > 105.0) tempColor = 31;
        else if (state.coolantC > 95.0) tempColor = 33;
        std::cout << "  \033[" << tempColor << "m";
        renderMiniBar("TEMP", tempPct, 10);
        std::cout << "\033[0m";

        // Battery
        int battPct = mapClamp(state.batteryV, 10.0, 15.0, 0.0, 1.0);
        int battColor = 32;
        if (state.batteryV < 11.0 || state.batteryV > 14.5) battColor = 31;
        std::cout << "  \033[" << battColor << "m";
        renderMiniBar("BATT", battPct, 10);
        std::cout << "\033[0m";

        std::cout << "  \033[1;37m└──────────┴──────────┴──────────┘\033[0m\n";
    }

    void renderMiniBar(const char* label, float value, int width) {
        int filled = (int)(width * std::max(0.0f, std::min(1.0f, value)));
        std::cout << " " << label << " ";
        for (int i = 0; i < width; i++) {
            if (i < filled) std::cout << "█";
            else std::cout << "░";
        }
        std::cout << " ";
    }
};

// ============================================================
// Global state
// ============================================================
static std::atomic<bool> g_shutdown{false};
static GaugeState g_state;
static SimulatedADC g_adc;
static TerminalRenderer g_renderer;

void signalHandler(int) {
    g_shutdown.store(true);
    std::cout << "\nShutting down...\n";
}

// ============================================================
// Manual mode
// ============================================================
void runManualMode() {
    std::cout << "\n=== Manual Test Mode ===\n";
    std::cout << "Commands:\n";
    std::cout << "  s <km/h>     Set speed\n";
    std::cout << "  r <rpm>      Set RPM\n";
    std::cout << "  f <0-1>      Set fuel level\n";
    std::cout << "  t <celsius>  Set coolant temp\n";
    std::cout << "  b <volts>    Set battery voltage\n";
    std::cout << "  q            Quit\n\n";

    while (!g_shutdown.load()) {
        std::cout << "> ";
        char cmd[64];
        if (!std::cin.getline(cmd, sizeof(cmd))) break;

        char* p = cmd;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0') continue;

        char command = p[0];
        float val = (p[1] == ' ') ? strtof(p + 2, nullptr) : 0.0f;

        switch (command) {
            case 's':
                g_state.speedKmh = val;
                std::cout << "Speed: " << val << " km/h\n";
                break;
            case 'r':
                g_state.rpm = val;
                std::cout << "RPM: " << val << "\n";
                break;
            case 'f':
                g_state.fuelLevel = std::max(0.0f, std::min(1.0f, val));
                std::cout << "Fuel: " << g_state.fuelLevel << "\n";
                break;
            case 't':
                g_state.coolantC = val;
                std::cout << "Temp: " << val << " C\n";
                break;
            case 'b':
                g_state.batteryV = val;
                std::cout << "Battery: " << val << " V\n";
                break;
            case 'q':
                return;
            default:
                std::cout << "Unknown command: " << command << " (type 'help')\n";
        }
    }
}

// ============================================================
// Test scenario runner
// ============================================================
struct TestStep {
    float speedKmh;
    float rpm;
    float fuelLevel;
    float coolantC;
    float batteryV;
    unsigned long durationMs;
};

class TestScenario {
public:
    void addStep(float speed, float rpm, float fuel, float temp, float batt, unsigned long ms) {
        _steps.push_back({speed, rpm, fuel, temp, batt, ms});
    }

    bool next(TestStep& step) {
        if (_index >= _steps.size()) return false;
        step = _steps[_index];
        _index++;
        return true;
    }

    void reset() { _index = 0; }
    bool isComplete() const { return _index >= _steps.size(); }
    size_t size() const { return _steps.size(); }

private:
    std::vector<TestStep> _steps;
    size_t _index = 0;
};

static TestScenario createAccelerateScenario() {
    TestScenario s;
    s.addStep(20.0f, 1200.0f, 0.75f, 92.0f, 13.0f, 5000);
    s.addStep(40.0f, 2400.0f, 0.73f, 93.0f, 13.2f, 5000);
    s.addStep(60.0f, 3600.0f, 0.70f, 94.0f, 13.5f, 5000);
    s.addStep(80.0f, 4800.0f, 0.67f, 95.0f, 13.8f, 5000);
    s.addStep(100.0f, 6000.0f, 0.65f, 96.0f, 14.0f, 5000);
    s.addStep(120.0f, 7000.0f, 0.62f, 97.0f, 14.2f, 5000);
    s.addStep(140.0f, 7500.0f, 0.60f, 98.0f, 14.0f, 5000);
    s.addStep(160.0f, 8000.0f, 0.58f, 99.0f, 13.8f, 5000);
    s.addStep(140.0f, 7000.0f, 0.60f, 98.0f, 13.5f, 5000);
    s.addStep(100.0f, 5000.0f, 0.63f, 96.0f, 13.2f, 5000);
    s.addStep(60.0f, 3000.0f, 0.67f, 95.0f, 13.0f, 5000);
    s.addStep(0.0f, 800.0f, 0.70f, 93.0f, 12.8f, 5000);
    return s;
}

static TestScenario createLowFuelScenario() {
    TestScenario s;
    s.addStep(40.0f, 2400.0f, 0.90f, 90.0f, 13.0f, 3000);
    s.addStep(40.0f, 2400.0f, 0.50f, 91.0f, 13.0f, 3000);
    s.addStep(40.0f, 2400.0f, 0.20f, 92.0f, 13.0f, 3000);
    s.addStep(40.0f, 2400.0f, 0.10f, 93.0f, 13.0f, 3000);
    return s;
}

static TestScenario createOverheatScenario() {
    TestScenario s;
    s.addStep(60.0f, 3600.0f, 0.5f, 90.0f, 13.0f, 3000);
    s.addStep(60.0f, 3600.0f, 0.5f, 100.0f, 13.0f, 3000);
    s.addStep(60.0f, 3600.0f, 0.5f, 110.0f, 13.0f, 3000);
    s.addStep(60.0f, 3600.0f, 0.5f, 120.0f, 13.0f, 3000);
    return s;
}

static TestScenario createBatteryDropScenario() {
    TestScenario s;
    s.addStep(80.0f, 4800.0f, 0.5f, 95.0f, 14.0f, 3000);
    s.addStep(80.0f, 4800.0f, 0.5f, 95.0f, 12.0f, 3000);
    s.addStep(80.0f, 4800.0f, 0.5f, 95.0f, 10.5f, 3000);
    return s;
}

static TestScenario createIdleScenario() {
    TestScenario s;
    s.addStep(0.0f, 0.0f, 0.8f, 90.0f, 12.6f, 5000);
    return s;
}

static TestScenario createRedlineScenario() {
    TestScenario s;
    s.addStep(80.0f, 4000.0f, 0.65f, 93.0f, 14.0f, 1500);
    s.addStep(120.0f, 6000.0f, 0.63f, 95.0f, 14.2f, 2000);
    s.addStep(160.0f, 7500.0f, 0.61f, 97.0f, 14.0f, 2000);
    s.addStep(200.0f, 8000.0f, 0.59f, 99.0f, 13.8f, 2000);
    s.addStep(160.0f, 6500.0f, 0.59f, 98.0f, 13.6f, 2000);
    s.addStep(80.0f, 3500.0f, 0.59f, 96.0f, 13.4f, 2000);
    s.addStep(0.0f, 850.0f, 0.59f, 94.0f, 13.2f, 2000);
    return s;
}

static const char* listScenarios() {
    return "Available scenarios: idle, accelerate, low-fuel, overheat, battery-drop, redline";
}

static TestScenario createScenario(const char* name) {
    if (strcmp(name, "idle") == 0) return createIdleScenario();
    if (strcmp(name, "accelerate") == 0) return createAccelerateScenario();
    if (strcmp(name, "low-fuel") == 0) return createLowFuelScenario();
    if (strcmp(name, "overheat") == 0) return createOverheatScenario();
    if (strcmp(name, "battery-drop") == 0) return createBatteryDropScenario();
    if (strcmp(name, "redline") == 0) return createRedlineScenario();
    return createAccelerateScenario(); // default
}

// ============================================================
// Unit tests
// ============================================================
int runUnitTests() {
    std::cout << "\n=== Running Unit Tests ===\n\n";

    SignalConverter converter;
    int passed = 0;
    int failed = 0;

    // Test 1: Speed conversion
    {
        converter.setVssPulsesPerKm(4000.0);
        // 4000 pulses in 1000ms = 4000 Hz = 1 km/h
        double speed = converter.convertSpeed(4000, 1000);
        bool ok = std::abs(speed - 1.0) < 0.01;
        std::cout << "  [Speed] 4000 pulses/1s = 1 km/h: " << (ok ? "PASS" : "FAIL")
                  << " (got " << speed << ")\n";
        if (ok) passed++; else failed++;
    }

    // Test 2: RPM conversion
    {
        converter.setTachPulsesPerRev(3.0);
        // 300 pulses in 1000ms = 300 Hz = (300/3)*60 = 6000 RPM
        double rpm = converter.convertRPM(300, 1000);
        bool ok = std::abs(rpm - 6000.0) < 0.1;
        std::cout << "  [RPM] 300 pulses/1s = 6000 RPM: " << (ok ? "PASS" : "FAIL")
                  << " (got " << rpm << ")\n";
        if (ok) passed++; else failed++;
    }

    // Test 3: Zero pulses
    {
        double speed = converter.convertSpeed(0, 1000);
        bool ok = speed == 0.0;
        std::cout << "  [Speed] 0 pulses = 0 km/h: " << (ok ? "PASS" : "FAIL") << "\n";
        if (ok) passed++; else failed++;
    }

    // Test 4: Zero window
    {
        double rpm = converter.convertRPM(100, 0);
        bool ok = rpm == 0.0;
        std::cout << "  [RPM] 0ms window = 0 RPM: " << (ok ? "PASS" : "FAIL") << "\n";
        if (ok) passed++; else failed++;
    }

    // Test 5: Scaling factor
    {
        converter.setVssPulsesPerKm(2000.0);
        // 2000 pulses in 1s = 2000 Hz = 1 km/h with 2000 pulses/km
        double speed = converter.convertSpeed(2000, 1000);
        bool ok = std::abs(speed - 1.0) < 0.01;
        std::cout << "  [Speed] 2000 pulses/1s with 2000 pulses/km = 1 km/h: "
                  << (ok ? "PASS" : "FAIL") << " (got " << speed << ")\n";
        if (ok) passed++; else failed++;
    }

    // Test 6: mapClamp utility
    {
        double v1 = mapClamp(50.0, 0.0, 100.0, 0.0, 1.0);
        bool ok1 = std::abs(v1 - 0.5) < 0.01;
        double v2 = mapClamp(-10.0, 0.0, 100.0, 0.0, 1.0);
        bool ok2 = v2 == 0.0;
        double v3 = mapClamp(150.0, 0.0, 100.0, 0.0, 1.0);
        bool ok3 = v3 == 1.0;
        std::cout << "  [mapClamp] linear/clamp: "
                  << (ok1 && ok2 && ok3 ? "PASS" : "FAIL") << "\n";
        if (ok1 && ok2 && ok3) passed++; else failed++;
    }

    std::cout << "\n  Results: " << passed << " passed, " << failed << " failed\n";
    return failed;
}

// ============================================================
// Forward declarations
unsigned long getMillis();

// ============================================================
// Main
// ============================================================
int main(int argc, char* argv[]) {
    signal(SIGINT, signalHandler);

    std::cout << "=== Speedometer Test Harness (macOS) ===\n";
    std::cout << "Simulated hardware — no Pi 5 required\n\n";

    // Parse args
    bool testMode = false;
    bool manualMode = false;
    bool unitTests = false;
    const char* scenarioName = "accelerate";

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--test") == 0) {
            testMode = true;
            if (i + 1 < argc && argv[i+1][0] != '-') {
                scenarioName = argv[++i];
            }
        } else if (strcmp(argv[i], "--manual") == 0) {
            manualMode = true;
        } else if (strcmp(argv[i], "--unit-tests") == 0 || strcmp(argv[i], "--tests") == 0) {
            unitTests = true;
        } else if (strcmp(argv[i], "--help") == 0) {
            std::cout << "Usage: speedometer-test [options]\n\n"
                      << "Options:\n"
                      << "  --test [scenario]  Run test scenario\n"
                      << "                     Scenarios: idle, accelerate, low-fuel,\n"
                      << "                                overheat, battery-drop, redline\n"
                      << "  --manual           Interactive manual control\n"
                      << "  --unit-tests       Run unit tests\n"
                      << "  --help             Show this help\n\n"
                      << "Examples:\n"
                      << "  speedometer-test --test accelerate\n"
                      << "  speedometer-test --manual\n"
                      << "  speedometer-test --unit-tests\n";
            return 0;
        }
    }

    // Run unit tests if requested
    if (unitTests) {
        int failures = runUnitTests();
        return failures > 0 ? 1 : 0;
    }

    // Initialize converter
    SignalConverter converter;
    converter.setVssPulsesPerKm(VSS_PULSES_PER_KM);
    converter.setTachPulsesPerRev(TACH_PULSES_PER_REV);

    // Initialize state
    g_state.speedKmh = 0.0f;
    g_state.rpm = 0.0f;
    g_state.fuelLevel = 0.8f;
    g_state.coolantC = 90.0f;
    g_state.batteryV = 12.6f;

    // Manual mode
    if (manualMode) {
        runManualMode();
        return 0;
    }

    // Test scenario mode
    if (testMode) {
        TestScenario scenario = createScenario(scenarioName);
        TestStep currentStep;
        unsigned long stepStart = 0;
        bool stepComplete = false;

        std::cout << "\n=== Test Scenario: " << scenarioName << " ===\n";
        std::cout << listScenarios() << "\n";
        std::cout << "Running " << scenario.size() << " steps...\n\n";

        scenario.reset();
        scenario.next(currentStep);
        stepStart = 0;
        stepComplete = false;

        // Set initial state
        g_state.speedKmh = currentStep.speedKmh;
        g_state.rpm = currentStep.rpm;
        g_state.fuelLevel = currentStep.fuelLevel;
        g_state.coolantC = currentStep.coolantC;
        g_state.batteryV = currentStep.batteryV;

        std::cout << "Step 1: " << currentStep.speedKmh << " km/h, "
                     << currentStep.rpm << " RPM\n";

        unsigned long lastLcdUpdate = 0;
        unsigned long lastPrint = 0;
        unsigned long startTime = 0;

        while (!g_shutdown.load()) {
            if (startTime == 0) startTime = getMillis();
            unsigned long now = getMillis() - startTime;

            // Advance scenario
            unsigned long elapsed = now - stepStart;
            if (elapsed >= currentStep.durationMs && !stepComplete) {
                stepComplete = true;
                if (scenario.next(currentStep)) {
                    g_state.speedKmh = currentStep.speedKmh;
                    g_state.rpm = currentStep.rpm;
                    stepStart = now;
                    stepComplete = false;
                    std::cout << "Step: " << currentStep.speedKmh << " km/h, "
                              << currentStep.rpm << " RPM\n";
                } else {
                    g_state.speedKmh = 0;
                    g_state.rpm = 0;
                    std::cout << "\nScenario complete. Showing final state for 3s...\n";
                    usleep(3000000);
                    break;
                }
            }

            // Update display
            if (now - lastLcdUpdate >= 100) {
                lastLcdUpdate = now;
                g_renderer.render(g_state);
            }

            // Diagnostics
            if (now - lastPrint >= 1000) {
                lastPrint = now;
                std::printf("[test] speed=%.1f rpm=%.0f fuel=%.2f temp=%.1fC bat=%.2fV\n",
                            g_state.speedKmh, g_state.rpm, g_state.fuelLevel,
                            g_state.coolantC, g_state.batteryV);
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }

        return 0;
    }

    // Default: run unit tests
    std::cout << "No mode specified. Running unit tests...\n\n";
    int failures = runUnitTests();
    if (failures == 0) {
        std::cout << "\nAll tests passed! Try:\n"
                  << "  speedometer-test --test accelerate\n"
                  << "  speedometer-test --manual\n";
    }
    return failures > 0 ? 1 : 0;
}

// ============================================================
// millisecond timer (POSIX)
// ============================================================
static struct timeval g_bootTime;

void initGetMillis() {
    gettimeofday(&g_bootTime, nullptr);
}

unsigned long getMillis() {
    struct timeval now;
    gettimeofday(&now, nullptr);
    return (now.tv_sec - g_bootTime.tv_sec) * 1000UL +
           (now.tv_usec - g_bootTime.tv_usec) / 1000UL;
}
