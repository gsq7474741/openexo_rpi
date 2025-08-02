#ifndef SENSORS_BNO055_LINUX_H
#define SENSORS_BNO055_LINUX_H

#include "common/types.h"
#include <cstdint>

namespace openexo {
namespace sensors {

/**
 * @brief BNO055 9轴IMU传感器Linux驱动
 * 
 * 替代Adafruit_BNO055库，提供与原Arduino代码兼容的接口
 */
class BNO055_Linux {
public:
    // BNO055寄存器地址
    enum class Register : uint8_t {
        CHIP_ID = 0x00,
        ACC_ID = 0x01,
        MAG_ID = 0x02,
        GYR_ID = 0x03,
        SW_REV_ID_LSB = 0x04,
        SW_REV_ID_MSB = 0x05,
        BL_REV_ID = 0x06,
        
        // 数据寄存器
        ACC_DATA_X_LSB = 0x08,
        ACC_DATA_X_MSB = 0x09,
        ACC_DATA_Y_LSB = 0x0A,
        ACC_DATA_Y_MSB = 0x0B,
        ACC_DATA_Z_LSB = 0x0C,
        ACC_DATA_Z_MSB = 0x0D,
        
        MAG_DATA_X_LSB = 0x0E,
        MAG_DATA_X_MSB = 0x0F,
        MAG_DATA_Y_LSB = 0x10,
        MAG_DATA_Y_MSB = 0x11,
        MAG_DATA_Z_LSB = 0x12,
        MAG_DATA_Z_MSB = 0x13,
        
        GYR_DATA_X_LSB = 0x14,
        GYR_DATA_X_MSB = 0x15,
        GYR_DATA_Y_LSB = 0x16,
        GYR_DATA_Y_MSB = 0x17,
        GYR_DATA_Z_LSB = 0x18,
        GYR_DATA_Z_MSB = 0x19,
        
        EUL_DATA_X_LSB = 0x1A,
        EUL_DATA_X_MSB = 0x1B,
        EUL_DATA_Y_LSB = 0x1C,
        EUL_DATA_Y_MSB = 0x1D,
        EUL_DATA_Z_LSB = 0x1E,
        EUL_DATA_Z_MSB = 0x1F,
        
        QUA_DATA_W_LSB = 0x20,
        QUA_DATA_W_MSB = 0x21,
        QUA_DATA_X_LSB = 0x22,
        QUA_DATA_X_MSB = 0x23,
        QUA_DATA_Y_LSB = 0x24,
        QUA_DATA_Y_MSB = 0x25,
        QUA_DATA_Z_LSB = 0x26,
        QUA_DATA_Z_MSB = 0x27,
        
        // 配置寄存器
        OPR_MODE = 0x3D,
        PWR_MODE = 0x3E,
        SYS_TRIGGER = 0x3F,
        TEMP_SOURCE = 0x40,
        AXIS_MAP_CONFIG = 0x41,
        AXIS_MAP_SIGN = 0x42,
        
        // 状态寄存器
        SYS_STAT = 0x39,
        SYS_ERR = 0x3A,
        SYS_CLK_STAT = 0x38,
        CALIB_STAT = 0x35,
        ST_RESULT = 0x36,
        INT_STA = 0x37,
        
        // 单位选择
        UNIT_SEL = 0x3B,
        
        // 温度
        TEMP = 0x34
    };
    
    // 操作模式
    enum class OperationMode : uint8_t {
        CONFIG = 0x00,
        ACCONLY = 0x01,
        MAGONLY = 0x02,
        GYRONLY = 0x03,
        ACCMAG = 0x04,
        ACCGYRO = 0x05,
        MAGGYRO = 0x06,
        AMG = 0x07,
        IMUPLUS = 0x08,
        COMPASS = 0x09,
        M4G = 0x0A,
        NDOF_FMC_OFF = 0x0B,
        NDOF = 0x0C
    };
    
    // 电源模式
    enum class PowerMode : uint8_t {
        NORMAL = 0x00,
        LOW_POWER = 0x01,
        SUSPEND = 0x02
    };

public:
    /**
     * @brief 构造函数
     * @param device_id 设备ID（未使用，保持与Adafruit库兼容）
     * @param address I2C地址
     */
    BNO055_Linux(int device_id = -1, uint8_t address = 0x28);

    /**
     * @brief 初始化BNO055传感器
     * @param mode 操作模式
     * @return true 初始化成功
     * @return false 初始化失败
     */
    bool begin(OperationMode mode = OperationMode::NDOF);

    /**
     * @brief 设置操作模式
     * @param mode 操作模式
     * @return true 设置成功
     * @return false 设置失败
     */
    bool setMode(OperationMode mode);

    /**
     * @brief 获取当前操作模式
     * @return OperationMode 当前模式
     */
    OperationMode getMode();

    /**
     * @brief 读取欧拉角（度）
     * @param roll 横滚角
     * @param pitch 俯仰角
     * @param yaw 偏航角
     * @return true 读取成功
     * @return false 读取失败
     */
    bool getEuler(float& roll, float& pitch, float& yaw);

    /**
     * @brief 读取四元数
     * @param w W分量
     * @param x X分量
     * @param y Y分量
     * @param z Z分量
     * @return true 读取成功
     * @return false 读取失败
     */
    bool getQuaternion(float& w, float& x, float& y, float& z);

    /**
     * @brief 读取加速度计数据（m/s²）
     * @param x X轴加速度
     * @param y Y轴加速度
     * @param z Z轴加速度
     * @return true 读取成功
     * @return false 读取失败
     */
    bool getAccel(float& x, float& y, float& z);

    /**
     * @brief 读取陀螺仪数据（rad/s）
     * @param x X轴角速度
     * @param y Y轴角速度
     * @param z Z轴角速度
     * @return true 读取成功
     * @return false 读取失败
     */
    bool getGyro(float& x, float& y, float& z);

    /**
     * @brief 读取磁力计数据（µT）
     * @param x X轴磁场
     * @param y Y轴磁场
     * @param z Z轴磁场
     * @return true 读取成功
     * @return false 读取失败
     */
    bool getMag(float& x, float& y, float& z);

    /**
     * @brief 读取温度
     * @return int8_t 温度（°C）
     */
    int8_t getTemp();

    /**
     * @brief 获取校准状态
     * @param sys 系统校准状态 (0-3)
     * @param gyro 陀螺仪校准状态 (0-3)
     * @param accel 加速度计校准状态 (0-3)
     * @param mag 磁力计校准状态 (0-3)
     */
    void getCalibration(uint8_t& sys, uint8_t& gyro, uint8_t& accel, uint8_t& mag);

    /**
     * @brief 检查传感器是否完全校准
     * @return true 完全校准
     * @return false 未完全校准
     */
    bool isFullyCalibrated();

    /**
     * @brief 读取完整的IMU数据
     * @param imu_data IMU数据结构
     * @return true 读取成功
     * @return false 读取失败
     */
    bool getIMUData(IMUData& imu_data);

    /**
     * @brief 软件复位
     * @return true 复位成功
     * @return false 复位失败
     */
    bool reset();

    /**
     * @brief 检查传感器是否连接
     * @return true 已连接
     * @return false 未连接
     */
    bool isConnected();

private:
    uint8_t device_address_;
    OperationMode current_mode_;
    bool initialized_;

    /**
     * @brief 读取寄存器
     * @param reg 寄存器地址
     * @param data 读取的数据
     * @param len 数据长度
     * @return true 读取成功
     * @return false 读取失败
     */
    bool readRegister(Register reg, uint8_t* data, size_t len);

    /**
     * @brief 写入寄存器
     * @param reg 寄存器地址
     * @param data 要写入的数据
     * @param len 数据长度
     * @return true 写入成功
     * @return false 写入失败
     */
    bool writeRegister(Register reg, const uint8_t* data, size_t len);

    /**
     * @brief 读取单个字节寄存器
     * @param reg 寄存器地址
     * @param value 读取的值
     * @return true 读取成功
     * @return false 读取失败
     */
    bool readByte(Register reg, uint8_t& value);

    /**
     * @brief 写入单个字节寄存器
     * @param reg 寄存器地址
     * @param value 要写入的值
     * @return true 写入成功
     * @return false 写入失败
     */
    bool writeByte(Register reg, uint8_t value);

    /**
     * @brief 读取16位数据（小端序）
     * @param reg 寄存器地址
     * @param value 读取的值
     * @return true 读取成功
     * @return false 读取失败
     */
    bool readWord(Register reg, int16_t& value);
};

} // namespace sensors
} // namespace openexo

#endif // SENSORS_BNO055_LINUX_H
