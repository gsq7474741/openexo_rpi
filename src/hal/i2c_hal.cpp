#include "hal/i2c_hal.h"
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <iostream>

namespace openexo {
namespace hal {

int I2C_HAL::i2c_fd_ = -1;
int I2C_HAL::bus_number_ = 1;
bool I2C_HAL::initialized_ = false;

bool I2C_HAL::init(int bus) {
    if (initialized_) {
        return true;
    }
    
    bus_number_ = bus;
    char device_path[20];
    snprintf(device_path, sizeof(device_path), "/dev/i2c-%d", bus);
    
    i2c_fd_ = open(device_path, O_RDWR);
    if (i2c_fd_ < 0) {
        std::cerr << "Failed to open I2C device: " << device_path << std::endl;
        return false;
    }
    
    initialized_ = true;
    return true;
}

bool I2C_HAL::setDevice(uint8_t device_addr) {
    if (!initialized_) {
        return false;
    }
    
    if (ioctl(i2c_fd_, I2C_SLAVE, device_addr) < 0) {
        std::cerr << "Failed to set I2C device address: 0x" << std::hex << device_addr << std::endl;
        return false;
    }
    
    return true;
}

bool I2C_HAL::write(uint8_t device_addr, uint8_t reg_addr, const uint8_t* data, size_t len) {
    if (!initialized_ || !setDevice(device_addr)) {
        return false;
    }
    
    // 创建写入缓冲区：寄存器地址 + 数据
    uint8_t* write_buffer = new uint8_t[len + 1];
    write_buffer[0] = reg_addr;
    memcpy(&write_buffer[1], data, len);
    
    ssize_t result = ::write(i2c_fd_, write_buffer, len + 1);
    delete[] write_buffer;
    
    return result == (ssize_t)(len + 1);
}

bool I2C_HAL::read(uint8_t device_addr, uint8_t reg_addr, uint8_t* data, size_t len) {
    if (!initialized_ || !setDevice(device_addr)) {
        return false;
    }
    
    // 先写入寄存器地址
    if (::write(i2c_fd_, &reg_addr, 1) != 1) {
        return false;
    }
    
    // 然后读取数据
    ssize_t result = ::read(i2c_fd_, data, len);
    return result == (ssize_t)len;
}

bool I2C_HAL::writeByte(uint8_t device_addr, uint8_t reg_addr, uint8_t data) {
    return write(device_addr, reg_addr, &data, 1);
}

bool I2C_HAL::readByte(uint8_t device_addr, uint8_t reg_addr, uint8_t& data) {
    return read(device_addr, reg_addr, &data, 1);
}

bool I2C_HAL::writeWord(uint8_t device_addr, uint8_t reg_addr, uint16_t data) {
    // 大端序写入
    uint8_t bytes[2] = {
        static_cast<uint8_t>((data >> 8) & 0xFF),
        static_cast<uint8_t>(data & 0xFF)
    };
    return write(device_addr, reg_addr, bytes, 2);
}

bool I2C_HAL::readWord(uint8_t device_addr, uint8_t reg_addr, uint16_t& data) {
    uint8_t bytes[2];
    if (read(device_addr, reg_addr, bytes, 2)) {
        // 大端序读取
        data = (static_cast<uint16_t>(bytes[0]) << 8) | bytes[1];
        return true;
    }
    return false;
}

std::vector<uint8_t> I2C_HAL::scanDevices() {
    std::vector<uint8_t> devices;
    
    if (!initialized_) {
        return devices;
    }
    
    for (uint8_t addr = 0x03; addr < 0x78; addr++) {
        if (deviceExists(addr)) {
            devices.push_back(addr);
        }
    }
    
    return devices;
}

bool I2C_HAL::deviceExists(uint8_t device_addr) {
    if (!initialized_) {
        return false;
    }
    
    if (ioctl(i2c_fd_, I2C_SLAVE, device_addr) < 0) {
        return false;
    }
    
    // 尝试读取一个字节
    uint8_t dummy;
    return ::read(i2c_fd_, &dummy, 1) >= 0;
}

bool I2C_HAL::setClockFrequency(uint32_t frequency) {
    // Linux I2C驱动通常在设备树中配置频率
    // 这里暂时不实现动态频率设置
    return true;
}

void I2C_HAL::close() {
    if (initialized_ && i2c_fd_ >= 0) {
        ::close(i2c_fd_);
        i2c_fd_ = -1;
        initialized_ = false;
    }
}

bool I2C_HAL::isInitialized() {
    return initialized_;
}

} // namespace hal
} // namespace openexo
