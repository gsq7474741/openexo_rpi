#include "hal/spi_hal.h"
#include <linux/spi/spidev.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <iostream>

namespace openexo {
namespace hal {

int SPI_HAL::spi_fd_ = -1;
int SPI_HAL::channel_ = 0;
uint32_t SPI_HAL::speed_ = 1000000;
SPIMode SPI_HAL::mode_ = SPIMode::MODE_0;
bool SPI_HAL::initialized_ = false;

bool SPI_HAL::init(int channel, uint32_t speed, SPIMode mode) {
    if (initialized_) {
        return true;
    }
    
    channel_ = channel;
    speed_ = speed;
    mode_ = mode;
    
    char device_path[20];
    snprintf(device_path, sizeof(device_path), "/dev/spidev0.%d", channel);
    
    spi_fd_ = open(device_path, O_RDWR);
    if (spi_fd_ < 0) {
        std::cerr << "Failed to open SPI device: " << device_path << std::endl;
        return false;
    }
    
    // 设置SPI模式
    uint8_t spi_mode = static_cast<uint8_t>(mode);
    if (ioctl(spi_fd_, SPI_IOC_WR_MODE, &spi_mode) < 0) {
        std::cerr << "Failed to set SPI mode" << std::endl;
        close();
        return false;
    }
    
    // 设置位宽
    uint8_t bits = 8;
    if (ioctl(spi_fd_, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0) {
        std::cerr << "Failed to set SPI bits per word" << std::endl;
        close();
        return false;
    }
    
    // 设置速度
    if (ioctl(spi_fd_, SPI_IOC_WR_MAX_SPEED_HZ, &speed_) < 0) {
        std::cerr << "Failed to set SPI speed" << std::endl;
        close();
        return false;
    }
    
    initialized_ = true;
    return true;
}

bool SPI_HAL::transfer(const uint8_t* tx_data, uint8_t* rx_data, size_t len) {
    if (!initialized_) {
        return false;
    }
    
    struct spi_ioc_transfer transfer_struct;
    memset(&transfer_struct, 0, sizeof(transfer_struct));
    
    transfer_struct.tx_buf = reinterpret_cast<uintptr_t>(tx_data);
    transfer_struct.rx_buf = reinterpret_cast<uintptr_t>(rx_data);
    transfer_struct.len = len;
    transfer_struct.speed_hz = speed_;
    transfer_struct.bits_per_word = 8;
    transfer_struct.delay_usecs = 0;
    
    int result = ioctl(spi_fd_, SPI_IOC_MESSAGE(1), &transfer_struct);
    return result >= 0;
}

bool SPI_HAL::write(const uint8_t* data, size_t len) {
    return transfer(data, nullptr, len);
}

bool SPI_HAL::read(uint8_t* data, size_t len) {
    // 创建全零的发送缓冲区
    uint8_t* tx_buffer = new uint8_t[len];
    memset(tx_buffer, 0, len);
    
    bool result = transfer(tx_buffer, data, len);
    delete[] tx_buffer;
    
    return result;
}

bool SPI_HAL::transferByte(uint8_t tx_byte, uint8_t& rx_byte) {
    return transfer(&tx_byte, &rx_byte, 1);
}

bool SPI_HAL::writeByte(uint8_t data) {
    uint8_t dummy;
    return transferByte(data, dummy);
}

bool SPI_HAL::readByte(uint8_t& data) {
    uint8_t tx_dummy = 0;
    return transferByte(tx_dummy, data);
}

bool SPI_HAL::setSpeed(uint32_t speed) {
    if (!initialized_) {
        return false;
    }
    
    speed_ = speed;
    return ioctl(spi_fd_, SPI_IOC_WR_MAX_SPEED_HZ, &speed_) >= 0;
}

bool SPI_HAL::setMode(SPIMode mode) {
    if (!initialized_) {
        return false;
    }
    
    mode_ = mode;
    uint8_t spi_mode = static_cast<uint8_t>(mode);
    return ioctl(spi_fd_, SPI_IOC_WR_MODE, &spi_mode) >= 0;
}

bool SPI_HAL::setBitsPerWord(uint8_t bits) {
    if (!initialized_) {
        return false;
    }
    
    return ioctl(spi_fd_, SPI_IOC_WR_BITS_PER_WORD, &bits) >= 0;
}

void SPI_HAL::close() {
    if (initialized_ && spi_fd_ >= 0) {
        ::close(spi_fd_);
        spi_fd_ = -1;
        initialized_ = false;
    }
}

bool SPI_HAL::isInitialized() {
    return initialized_;
}

void SPI_HAL::getConfig(int& channel, uint32_t& speed, SPIMode& mode) {
    channel = channel_;
    speed = speed_;
    mode = mode_;
}

} // namespace hal
} // namespace openexo
