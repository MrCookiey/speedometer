#include "signals/signal_reader.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <cstring>
#include <cstdio>
#include <iostream>
#include <chrono>

// ============================================================
// SignalReader implementation
// ============================================================

static int exportGpio(int pin) {
    int fd = open("/sys/class/gpio/export", O_WRONLY);
    if (fd < 0) return -1;
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", pin);
    write(fd, buf, strlen(buf));
    close(fd);
    usleep(100000);    // 100ms for kernel to create sysfs entry
    return 0;
}

static int unexportGpio(int pin) {
    int fd = open("/sys/class/gpio/unexport", O_WRONLY);
    if (fd < 0) return -1;
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", pin);
    write(fd, buf, strlen(buf));
    close(fd);
    return 0;
}

static int configureGpio(int pin, const char* direction) {
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/direction", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0) return -1;
    write(fd, direction, strlen(direction));
    close(fd);
    return 0;
}

static int openGpioValue(int pin) {
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/value", pin);
    return open(path, O_RDWR);
}

void SignalReader::begin(int pin, TimestampRing* ring) {
    _pin = pin;
    _ring = ring;
    _pulseCount = 0;
    _initialized = false;
    _lastEdgeTime = 0;
    _gpioFd = -1;

    // Export GPIO pin
    if (exportGpio(pin) < 0) {
        std::cerr << "SignalReader: failed to export GPIO" << pin << std::endl;
        return;
    }

    // Configure as input with edge interrupt
    if (configureGpio(pin, "in") < 0) {
        std::cerr << "SignalReader: failed to configure GPIO" << pin << " as input" << std::endl;
        unexportGpio(pin);
        return;
    }

    // Open value file for epoll
    _gpioFd = openGpioValue(pin);
    if (_gpioFd < 0) {
        std::cerr << "SignalReader: failed to open GPIO" << pin << " value" << std::endl;
        unexportGpio(pin);
        _gpioFd = -1;
        return;
    }

    // Set to edge-triggered mode (both rising and falling)
    char edgeBuf[] = "both";
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/edge", pin);
    int edgeFd = open(path, O_WRONLY);
    if (edgeFd >= 0) {
        write(edgeFd, edgeBuf, strlen(edgeBuf));
        close(edgeFd);
    }

    if (_ring) _ring->init();
    std::cout << "SignalReader: GPIO" << pin << " configured for edge interrupts" << std::endl;
}

void SignalReader::processInterrupt() {
    if (_gpioFd < 0) return;

    // Read value -- this also clears the interrupt
    char buf[2];
    ssize_t ret = read(_gpioFd, buf, 2);
    if (ret <= 0) return;

    // Get timestamp in microseconds
    auto now = std::chrono::steady_clock::now();
    uint32_t nowUs = (uint32_t)std::chrono::duration_cast<std::chrono::microseconds>(
        now.time_since_epoch()).count();

    _pulseCount++;

    // Debounce: ignore edges within 100us of last edge
    if (!_initialized || (nowUs - _lastEdgeTime) > 100) {
        _lastEdgeTime = nowUs;
        _initialized = true;
        if (_ring) {
            _ring->push(nowUs);
        }
    }
}

float SignalReader::getFrequency(unsigned long window_ms) {
    if (!_initialized) return 0.0f;

    auto snap = _ring->takeSnapshot(_ringMutex);

    if (snap.count < 2) return 0.0f;

    // Get current time
    auto now = std::chrono::steady_clock::now();
    uint32_t nowUs = (uint32_t)std::chrono::duration_cast<std::chrono::microseconds>(
        now.time_since_epoch()).count();
    uint32_t cutoff = nowUs - (uint32_t)(window_ms * 1000UL);

    uint32_t recentTs = 0;
    uint32_t oldTs = UINT32_MAX;
    int validCount = 0;

    for (uint16_t i = 0; i < snap.count; i++) {
        uint32_t t = snap.timestamps[i];
        if (t >= cutoff) {
            if (recentTs == 0) recentTs = t;
            validCount++;
        }
        if (t < cutoff) {
            oldTs = t;
        }
    }

    if (validCount < 2) return 0.0f;

    // Frequency = pulses / time_span
    float timeSpanSec = (float)(recentTs - oldTs) / 1000000.0f;
    if (timeSpanSec < 0.0001f) return 0.0f;

    return (float)validCount / timeSpanSec;
}

uint32_t SignalReader::getPulseCount() {
    return _pulseCount;
}

void SignalReader::reset() {
    _pulseCount = 0;
    if (_ring) _ring->init();
    _lastEdgeTime = 0;
    _initialized = false;
}

SignalReader::~SignalReader() {
    if (_gpioFd >= 0) {
        close(_gpioFd);
        _gpioFd = -1;
    }
    if (_pin >= 0) {
        unexportGpio(_pin);
    }
}
