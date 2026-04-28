#pragma once

#include <cstdint>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>

// ============================================================
// SPI wrapper for Raspberry Pi — wraps spidev with common
// operations used by TFT LCD and external ADC.
// ============================================================
class SPIWrapper {
public:
    SPIWrapper();
    ~SPIWrapper();

     // Open /dev/spidev0.0 with given mode, max Hz, and bit order
    bool open(int mode = 0, uint32_t max_hz = 1000000, uint8_t bits = 8);

     // Close the device file descriptor
    void close();

     // Full SPI transfer (bidirectional) — returns result of ioctl
    int transfer(const uint8_t* tx, uint8_t* rx, size_t len);

     // Send-only transfer (rx must be null or ignored)
    int send(const uint8_t* data, size_t len);

    int fd() const { return _fd; }

private:
    int _fd = -1;
};
