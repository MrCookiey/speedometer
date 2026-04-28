#pragma once

#include <cstdint>
#include <mutex>

// Lock-free ring buffer for interrupt timestamps
// Capacity must be a power of two
static constexpr int TS_RING_CAPACITY = 256;
static constexpr int TS_RING_MASK       = TS_RING_CAPACITY - 1;

struct TimestampRing {
    volatile uint32_t buffer[TS_RING_CAPACITY];
    volatile uint16_t head;
    volatile uint16_t tail;
    volatile uint8_t  count;

    void init() {
        head = 0;
        tail = 0;
        count = 0;
    }

    // Called from interrupt context -- lock-free
    void push(uint32_t ts) {
        if (count >= TS_RING_CAPACITY) {
            // Overflow: advance tail to discard oldest
            tail = (tail + 1) & TS_RING_MASK;
        } else {
            count++;
        }
        buffer[head] = ts;
        head = (head + 1) & TS_RING_MASK;
    }

    // Called from main loop -- thread-safe with mutex
    struct Snapshot {
        uint32_t timestamps[TS_RING_CAPACITY];
        uint16_t count;
    };

    Snapshot takeSnapshot(std::mutex& mtx) {
        Snapshot snap;
        std::lock_guard<std::mutex> lock(mtx);
        snap.count = count;
        uint16_t h = head;
        uint16_t t = tail;

        if (h >= t) {
            for (uint16_t i = 0; i < snap.count; i++) {
                snap.timestamps[i] = buffer[(t + i) & TS_RING_MASK];
            }
        } else {
            for (uint16_t i = 0; i < snap.count; i++) {
                snap.timestamps[i] = buffer[(t + i) & TS_RING_MASK];
            }
        }
        return snap;
    }
};

// ============================================================
// SignalReader -- measures pulse frequency via GPIO interrupt
// Uses Linux sysfs GPIO + epoll for edge-triggered interrupts
// ============================================================

class SignalReader {
public:
    // Initialize with GPIO pin number (BCM) and ring buffer
    void begin(int pin, TimestampRing* ring);

    // Call periodically to get frequency in Hz over the last window_ms
    // Returns 0.0 if not enough data
    float getFrequency(unsigned long window_ms = 100);

    // Reset counters -- useful for rolling measurement
    void reset();

    // Raw pulse count since last reset
    uint32_t getPulseCount();

    // Get timestamp snapshot for advanced analysis
    TimestampRing::Snapshot getTimestamps();

    // Get GPIO value fd for epoll registration
    int getGpioFd() const { return _gpioFd; }

    // Process one GPIO interrupt (called from epoll loop)
    void processInterrupt();

    // Cleanup GPIO
    ~SignalReader();

private:
    int _pin = -1;
    int _gpioFd = -1;      // sysfs GPIO value fd for epoll
    TimestampRing* _ring = nullptr;
    volatile uint32_t _pulseCount = 0;
    volatile bool _initialized = false;
    volatile uint32_t _lastEdgeTime = 0;
    std::mutex _ringMutex;
};
