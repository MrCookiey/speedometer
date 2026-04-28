#include "spi_wrapper.h"

SPIWrapper::SPIWrapper() {}

SPIWrapper::~SPIWrapper() {
    close();
}

bool SPIWrapper::open(int mode, uint32_t max_hz, uint8_t bits) {
    _fd = open("/dev/spidev0.0", O_RDWR);
    if (_fd < 0) return false;

    // Mode: CPOL=bit0, CPHA=bit1
    int ret = ioctl(_fd, SPI_IOC_WR_MODE, &mode);
    if (ret < 0) { close(); return false; }

    // Bits per word
    ret = ioctl(_fd, SPI_IOC_WR_BITS_PER_WORD, &bits);
    if (ret < 0) { close(); return false; }

    // Max speed Hz
    ret = ioctl(_fd, SPI_IOC_WR_MAX_SPEED_HZ, &max_hz);
    if (ret < 0) { close(); return false; }

    // LSB first = false (MSB first, standard)
    uint8_t lsb = 0;
    ret = ioctl(_fd, SPI_IOC_WR_LSB_FIRST, &lsb);
    if (ret < 0) { close(); return false; }

    return true;
}

void SPIWrapper::close() {
    if (_fd >= 0) {
        ::close(_fd);
        _fd = -1;
    }
}

int SPIWrapper::transfer(const uint8_t* tx, uint8_t* rx, size_t len) {
    if (_fd < 0 || len == 0) return -1;

    struct spi_ioc_transfer tr = {};
    tr.tx_buf = (uintptr_t)tx;
    tr.rx_buf = (uintptr_t)rx;
    tr.len = len;
    tr.speed_hz = 0; // use default set via ioctl
    tr.bits_per_word = 0;
    tr.delay_usecs = 0;
    tr.cs_change = 0;

    return ioctl(_fd, SPI_IOC_MESSAGE(1), &tr);
}

int SPIWrapper::send(const uint8_t* data, size_t len) {
    if (_fd < 0 || len == 0) return -1;

    struct spi_ioc_transfer tr = {};
    tr.tx_buf = (uintptr_t)data;
    tr.rx_buf = 0; // discard RX
    tr.len = len;
    tr.speed_hz = 0;
    tr.bits_per_word = 0;
    tr.delay_usecs = 0;
    tr.cs_change = 0;

    return ioctl(_fd, SPI_IOC_MESSAGE(1), &tr);
}
