#ifndef HAL_I2C_HAL_H
#define HAL_I2C_HAL_H

#include <cstdint>
#include <vector>

namespace openexo {
namespace hal {

/**
 * @brief I2C硬件抽象层
 * 提供统一的I2C操作接口，底层使用Linux I2C接口
 */
class I2C_HAL {
public:
    /**
     * @brief 初始化I2C总线
     * @param bus I2C总线号 (通常为1)
     * @return true 初始化成功
     * @return false 初始化失败
     */
    static bool init(int bus = 1);

    /**
     * @brief 写入数据到I2C设备
     * @param device_addr 设备地址
     * @param reg_addr 寄存器地址
     * @param data 要写入的数据
     * @param len 数据长度
     * @return true 写入成功
     * @return false 写入失败
     */
    static bool write(uint8_t device_addr, uint8_t reg_addr, const uint8_t* data, size_t len);

    /**
     * @brief 从I2C设备读取数据
     * @param device_addr 设备地址
     * @param reg_addr 寄存器地址
     * @param data 读取数据缓冲区
     * @param len 要读取的数据长度
     * @return true 读取成功
     * @return false 读取失败
     */
    static bool read(uint8_t device_addr, uint8_t reg_addr, uint8_t* data, size_t len);

    /**
     * @brief 写入单个字节
     * @param device_addr 设备地址
     * @param reg_addr 寄存器地址
     * @param data 要写入的字节
     * @return true 写入成功
     * @return false 写入失败
     */
    static bool writeByte(uint8_t device_addr, uint8_t reg_addr, uint8_t data);

    /**
     * @brief 读取单个字节
     * @param device_addr 设备地址
     * @param reg_addr 寄存器地址
     * @param data 读取的字节
     * @return true 读取成功
     * @return false 读取失败
     */
    static bool readByte(uint8_t device_addr, uint8_t reg_addr, uint8_t& data);

    /**
     * @brief 写入16位数据（大端序）
     * @param device_addr 设备地址
     * @param reg_addr 寄存器地址
     * @param data 要写入的16位数据
     * @return true 写入成功
     * @return false 写入失败
     */
    static bool writeWord(uint8_t device_addr, uint8_t reg_addr, uint16_t data);

    /**
     * @brief 读取16位数据（大端序）
     * @param device_addr 设备地址
     * @param reg_addr 寄存器地址
     * @param data 读取的16位数据
     * @return true 读取成功
     * @return false 读取失败
     */
    static bool readWord(uint8_t device_addr, uint8_t reg_addr, uint16_t& data);

    /**
     * @brief 扫描I2C总线上的设备
     * @return std::vector<uint8_t> 发现的设备地址列表
     */
    static std::vector<uint8_t> scanDevices();

    /**
     * @brief 检查设备是否存在
     * @param device_addr 设备地址
     * @return true 设备存在
     * @return false 设备不存在
     */
    static bool deviceExists(uint8_t device_addr);

    /**
     * @brief 设置I2C时钟频率
     * @param frequency 频率（Hz）
     * @return true 设置成功
     * @return false 设置失败
     */
    static bool setClockFrequency(uint32_t frequency);

    /**
     * @brief 关闭I2C总线
     */
    static void close();

    /**
     * @brief 检查初始化状态
     * @return true 已初始化
     * @return false 未初始化
     */
    static bool isInitialized();

private:
    static int i2c_fd_;
    static int bus_number_;
    static bool initialized_;

    /**
     * @brief 设置当前操作的设备地址
     * @param device_addr 设备地址
     * @return true 设置成功
     * @return false 设置失败
     */
    static bool setDevice(uint8_t device_addr);
};

} // namespace hal
} // namespace openexo

#endif // HAL_I2C_HAL_H
