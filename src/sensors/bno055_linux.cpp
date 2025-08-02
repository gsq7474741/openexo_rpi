#include "sensors/bno055_linux.h"
#include "hal/i2c_hal.h"
#include "hal/gpio_hal.h"
#include <cmath>
#include <iostream>

namespace openexo {
namespace sensors {

BNO055_Linux::BNO055_Linux(int device_id, uint8_t address)
    : device_address_(address), current_mode_(OperationMode::CONFIG), initialized_(false) {
    // device_id参数保持与Adafruit库兼容，但在Linux下不使用
}

bool BNO055_Linux::begin(OperationMode mode) {
    if (initialized_) {
        return true;
    }
    
    // 初始化I2C
    if (!hal::I2C_HAL::init()) {
        std::cerr << "Failed to initialize I2C for BNO055" << std::endl;
        return false;
    }
    
    // 检查芯片ID
    uint8_t chip_id;
    if (!readByte(Register::CHIP_ID, chip_id)) {
        std::cerr << "Failed to read BNO055 chip ID" << std::endl;
        return false;
    }
    
    if (chip_id != 0xA0) {
        std::cerr << "Invalid BNO055 chip ID: 0x" << std::hex << chip_id << std::endl;
        return false;
    }
    
    // 软件复位
    if (!reset()) {
        std::cerr << "Failed to reset BNO055" << std::endl;
        return false;
    }
    
    // 等待复位完成
    hal::GPIO_HAL::delay(650);
    
    // 设置电源模式为正常模式
    if (!writeByte(Register::PWR_MODE, static_cast<uint8_t>(PowerMode::NORMAL))) {
        std::cerr << "Failed to set BNO055 power mode" << std::endl;
        return false;
    }
    
    hal::GPIO_HAL::delay(10);
    
    // 设置页面ID为0
    if (!writeByte(static_cast<Register>(0x07), 0x00)) {
        std::cerr << "Failed to set BNO055 page ID" << std::endl;
        return false;
    }
    
    // 设置系统触发器为外部晶振
    if (!writeByte(Register::SYS_TRIGGER, 0x80)) {
        std::cerr << "Failed to set BNO055 system trigger" << std::endl;
        return false;
    }
    
    hal::GPIO_HAL::delay(10);
    
    // 设置单位：
    // 加速度: m/s² (0x00)
    // 角速度: rad/s (0x02)
    // 欧拉角: 度 (0x00)
    // 温度: 摄氏度 (0x00)
    uint8_t unit_sel = 0x02; // 只设置角速度为rad/s
    if (!writeByte(Register::UNIT_SEL, unit_sel)) {
        std::cerr << "Failed to set BNO055 units" << std::endl;
        return false;
    }
    
    // 设置操作模式
    if (!setMode(mode)) {
        std::cerr << "Failed to set BNO055 operation mode" << std::endl;
        return false;
    }
    
    hal::GPIO_HAL::delay(20);
    
    initialized_ = true;
    return true;
}

bool BNO055_Linux::setMode(OperationMode mode) {
    if (!initialized_) {
        return false;
    }
    
    // 切换到配置模式
    if (current_mode_ != OperationMode::CONFIG) {
        if (!writeByte(Register::OPR_MODE, static_cast<uint8_t>(OperationMode::CONFIG))) {
            return false;
        }
        hal::GPIO_HAL::delay(25);
    }
    
    // 设置新模式
    if (!writeByte(Register::OPR_MODE, static_cast<uint8_t>(mode))) {
        return false;
    }
    
    current_mode_ = mode;
    
    if (mode != OperationMode::CONFIG) {
        hal::GPIO_HAL::delay(600); // 等待模式切换完成
    }
    
    return true;
}

BNO055_Linux::OperationMode BNO055_Linux::getMode() {
    uint8_t mode;
    if (readByte(Register::OPR_MODE, mode)) {
        return static_cast<OperationMode>(mode);
    }
    return OperationMode::CONFIG;
}

bool BNO055_Linux::readByte(Register reg, uint8_t& value) {
    return hal::I2C_HAL::readByte(device_address_, static_cast<uint8_t>(reg), value);
}

bool BNO055_Linux::writeByte(Register reg, uint8_t value) {
    return hal::I2C_HAL::writeByte(device_address_, static_cast<uint8_t>(reg), value);
}

bool BNO055_Linux::readRegister(Register reg, uint8_t* data, size_t len) {
    return hal::I2C_HAL::read(device_address_, static_cast<uint8_t>(reg), data, len);
}

bool BNO055_Linux::writeRegister(Register reg, const uint8_t* data, size_t len) {
    return hal::I2C_HAL::write(device_address_, static_cast<uint8_t>(reg), data, len);
}

bool BNO055_Linux::readWord(Register reg, int16_t& value) {
    uint8_t data[2];
    if (readRegister(reg, data, 2)) {
        // BNO055使用小端序
        value = static_cast<int16_t>(data[0] | (data[1] << 8));
        return true;
    }
    return false;
}

bool BNO055_Linux::getEuler(float& roll, float& pitch, float& yaw) {
    if (!initialized_) {
        return false;
    }
    
    int16_t x, y, z;
    
    if (!readWord(Register::EUL_DATA_X_LSB, x) ||
        !readWord(Register::EUL_DATA_Y_LSB, y) ||
        !readWord(Register::EUL_DATA_Z_LSB, z)) {
        return false;
    }
    
    // 转换为度（BNO055欧拉角分辨率为1度 = 16 LSB）
    roll = x / 16.0f;
    pitch = y / 16.0f;
    yaw = z / 16.0f;
    
    return true;
}

bool BNO055_Linux::getQuaternion(float& w, float& x, float& y, float& z) {
    if (!initialized_) {
        return false;
    }
    
    int16_t qw, qx, qy, qz;
    
    if (!readWord(Register::QUA_DATA_W_LSB, qw) ||
        !readWord(Register::QUA_DATA_X_LSB, qx) ||
        !readWord(Register::QUA_DATA_Y_LSB, qy) ||
        !readWord(Register::QUA_DATA_Z_LSB, qz)) {
        return false;
    }
    
    // 转换为浮点数（四元数分辨率为1 = 16384 LSB）
    const float scale = 1.0f / 16384.0f;
    w = qw * scale;
    x = qx * scale;
    y = qy * scale;
    z = qz * scale;
    
    return true;
}

bool BNO055_Linux::getAccel(float& x, float& y, float& z) {
    if (!initialized_) {
        return false;
    }
    
    int16_t ax, ay, az;
    
    if (!readWord(Register::ACC_DATA_X_LSB, ax) ||
        !readWord(Register::ACC_DATA_Y_LSB, ay) ||
        !readWord(Register::ACC_DATA_Z_LSB, az)) {
        return false;
    }
    
    // 转换为m/s²（加速度分辨率为1 m/s² = 100 LSB）
    x = ax / 100.0f;
    y = ay / 100.0f;
    z = az / 100.0f;
    
    return true;
}

bool BNO055_Linux::getGyro(float& x, float& y, float& z) {
    if (!initialized_) {
        return false;
    }
    
    int16_t gx, gy, gz;
    
    if (!readWord(Register::GYR_DATA_X_LSB, gx) ||
        !readWord(Register::GYR_DATA_Y_LSB, gy) ||
        !readWord(Register::GYR_DATA_Z_LSB, gz)) {
        return false;
    }
    
    // 转换为rad/s（角速度分辨率为1 rad/s = 900 LSB）
    x = gx / 900.0f;
    y = gy / 900.0f;
    z = gz / 900.0f;
    
    return true;
}

bool BNO055_Linux::getMag(float& x, float& y, float& z) {
    if (!initialized_) {
        return false;
    }
    
    int16_t mx, my, mz;
    
    if (!readWord(Register::MAG_DATA_X_LSB, mx) ||
        !readWord(Register::MAG_DATA_Y_LSB, my) ||
        !readWord(Register::MAG_DATA_Z_LSB, mz)) {
        return false;
    }
    
    // 转换为µT（磁场分辨率为1 µT = 16 LSB）
    x = mx / 16.0f;
    y = my / 16.0f;
    z = mz / 16.0f;
    
    return true;
}

int8_t BNO055_Linux::getTemp() {
    uint8_t temp;
    if (readByte(Register::TEMP, temp)) {
        return static_cast<int8_t>(temp);
    }
    return 0;
}

void BNO055_Linux::getCalibration(uint8_t& sys, uint8_t& gyro, uint8_t& accel, uint8_t& mag) {
    uint8_t calib_stat;
    if (readByte(Register::CALIB_STAT, calib_stat)) {
        sys = (calib_stat >> 6) & 0x03;
        gyro = (calib_stat >> 4) & 0x03;
        accel = (calib_stat >> 2) & 0x03;
        mag = calib_stat & 0x03;
    } else {
        sys = gyro = accel = mag = 0;
    }
}

bool BNO055_Linux::isFullyCalibrated() {
    uint8_t sys, gyro, accel, mag;
    getCalibration(sys, gyro, accel, mag);
    return (sys == 3 && gyro == 3 && accel == 3 && mag == 3);
}

bool BNO055_Linux::getIMUData(IMUData& imu_data) {
    if (!getEuler(imu_data.roll, imu_data.pitch, imu_data.yaw) ||
        !getAccel(imu_data.accel_x, imu_data.accel_y, imu_data.accel_z) ||
        !getGyro(imu_data.gyro_x, imu_data.gyro_y, imu_data.gyro_z)) {
        return false;
    }
    
    imu_data.timestamp = hal::GPIO_HAL::micros();
    return true;
}

bool BNO055_Linux::reset() {
    // 触发软件复位
    if (!writeByte(Register::SYS_TRIGGER, 0x20)) {
        return false;
    }
    
    // 等待复位完成
    hal::GPIO_HAL::delay(650);
    
    // 检查芯片ID确认复位成功
    uint8_t chip_id;
    for (int i = 0; i < 10; i++) {
        if (readByte(Register::CHIP_ID, chip_id) && chip_id == 0xA0) {
            return true;
        }
        hal::GPIO_HAL::delay(10);
    }
    
    return false;
}

bool BNO055_Linux::isConnected() {
    uint8_t chip_id;
    return readByte(Register::CHIP_ID, chip_id) && chip_id == 0xA0;
}

} // namespace sensors
} // namespace openexo
