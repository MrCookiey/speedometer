#include "signals/pulse_generator.h"
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <sched.h>
#include <chrono>
#include <iostream>

// ============================================================
// PulseGenerator implementation
// ============================================================

PulseGenerator::PulseGenerator() {}

PulseGenerator::~PulseGenerator() {
    stop();
}

static int exportGpio(int pin) {
    int fd = open("/sys/class/gpio/export", O_WRONLY);
    if (fd < 0) return -1;
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", pin);
    write(fd, buf, strlen(buf));
    close(fd);
    usleep(100000);
    return 0;
}

static int setGpioDirection(int pin, const char* dir) {
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/direction", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0) return -1;
    write(fd, dir, strlen(dir));
    close(fd);
    return 0;
}

static int openGpioValue(int pin) {
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/value", pin);
    return open(path, O_RDWR);
}

bool PulseGenerator::begin(int pin, int pwmChannel) {
    _pin = pin;
    _pwmChannel = pwmChannel;

    if (exportGpio(pin) < 0) {
        std::cerr << "PulseGenerator: failed to export GPIO " << pin << std::endl;
        return false;
    }
    if (setGpioDirection(pin, "out") < 0) {
        std::cerr << "PulseGenerator: failed to set GPIO " << pin << " as output" << std::endl;
        return false;
    }

    // Start low
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/value", pin);
    int fd = open(path, O_WRONLY);
    if (fd >= 0) {
        write(fd, "0", 1);
        close(fd);
    }

    return true;
}

void PulseGenerator::togglePin() {
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/value", _pin);
    int fd = open(path, O_RDWR);
    if (fd < 0) return;

    // Read current state
    char state[2] = {0, 0};
    read(fd, state, 2);
    char next = (state[0] == '1') ? '0' : '1';
    write(fd, &next, 1);
    close(fd);
}

void PulseGenerator::setFrequency(float hz) {
    _targetHz.store(hz);
}

void PulseGenerator::worker() {
    while (_running.load()) {
        float hz = _targetHz.load();
        if (hz <= 0.0f) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        // Period in microseconds
        uint64_t periodUs = (uint64_t)(1000000.0f / hz);
        uint64_t highUs = periodUs / 2;
        uint64_t lowUs = periodUs - highUs;

        togglePin();
        std::this_thread::sleep_for(std::chrono::microseconds(highUs));
        togglePin();
        std::this_thread::sleep_for(std::chrono::microseconds(lowUs));
    }
}

void PulseGenerator::start() {
    if (_running.load()) return;
    _running.store(true);
    _worker = std::thread(&PulseGenerator::worker, this);
}

void PulseGenerator::stop() {
    if (!_running.load()) return;
    _running.store(false);
    if (_worker.joinable()) _worker.join();

    // Set pin low
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/value", _pin);
    int fd = open(path, O_WRONLY);
    if (fd >= 0) {
        write(fd, "0", 1);
        close(fd);
    }
}

// ============================================================
// TestScenario implementation
// ============================================================

void TestScenario::addStep(float speed, float rpm, float fuel, float temp, float batt, unsigned long ms) {
    _steps.push_back({ speed, rpm, fuel, temp, batt, ms });
}

bool TestScenario::next(TestStep& step) {
    if (_index >= _steps.size()) return false;
    step = _steps[_index];
    _index++;
    return true;
}

void TestScenario::reset() {
    _index = 0;
}

// ============================================================
// Predefined test scenarios
// ============================================================

static TestScenario createIdleScenario() {
    TestScenario s;
    s.addStep(0.0f, 0.0f, 0.8f, 90.0f, 12.6f, 3000);
    return s;
}

static TestScenario createAccelerateScenario() {
    TestScenario s;
    // 0-100 km/h in 5-second increments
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
    s.addStep(80.0f, 4800.0f, 0.5f, 95.0f, 9.0f, 3000);
    s.addStep(80.0f, 4800.0f, 0.5f, 95.0f, 11.0f, 3000);
    s.addStep(80.0f, 4800.0f, 0.5f, 95.0f, 14.0f, 3000);
    return s;
}

static TestScenario createRedlineScenario() {
    TestScenario s;
    s.addStep(100.0f, 5000.0f, 0.5f, 90.0f, 13.5f, 2000);
    s.addStep(100.0f, 6000.0f, 0.5f, 92.0f, 13.5f, 2000);
    s.addStep(100.0f, 7000.0f, 0.5f, 94.0f, 13.5f, 2000);
    s.addStep(100.0f, 7500.0f, 0.5f, 96.0f, 13.5f, 2000);
    s.addStep(100.0f, 8000.0f, 0.5f, 98.0f, 13.5f, 2000);
    s.addStep(100.0f, 7000.0f, 0.5f, 96.0f, 13.5f, 2000);
    s.addStep(100.0f, 5000.0f, 0.5f, 94.0f, 13.5f, 2000);
    return s;
}

// Scenario factory
static TestScenario createScenario(const char* name) {
    if (strcmp(name, "idle") == 0) return createIdleScenario();
    if (strcmp(name, "accelerate") == 0) return createAccelerateScenario();
    if (strcmp(name, "low-fuel") == 0) return createLowFuelScenario();
    if (strcmp(name, "overheat") == 0) return createOverheatScenario();
    if (strcmp(name, "battery-drop") == 0) return createBatteryDropScenario();
    if (strcmp(name, "redline") == 0) return createRedlineScenario();
    return createAccelerateScenario(); // default
}

static const char* listScenarios() {
    return "Available scenarios:\n"
           "  idle           - Stationary, engine idling\n"
           "  accelerate     - 0-160 km/h acceleration cycle\n"
           "  low-fuel       - Fuel warning threshold test\n"
           "  overheat       - Coolant temperature warning\n"
           "  battery-drop   - Battery voltage low/restore\n"
           "  redline        - Tachometer redline test\n";
}
