#ifndef HAL_SPI_HAL_H
#define HAL_SPI_HAL_H

#include <cstdint>
#include <vector>

namespace openexo {
namespace hal {

// SPI模式定义
enum class SPIMode {
    MODE_0 = 0,  // CPOL=0, CPHA=0
    MODE_1 = 1,  // CPOL=0, CPHA=1
    MODE_2 = 2,  // CPOL=1, CPHA=0
    MODE_3 = 3   // CPOL=1, CPHA=1
};

/**
 * @brief SPI硬件抽象层
 * 提供统一的SPI操作接口，底层使用Linux spidev接口
 */
class SPI_HAL {
public:
    /**
     * @brief 初始化SPI总线
     * @param channel SPI通道号 (0或1)
     * @param speed 时钟频率 (Hz)
     * @param mode SPI模式
     * @return true 初始化成功
     * @return false 初始化失败
     */
    static bool init(int channel, uint32_t speed = 1000000, SPIMode mode = SPIMode::MODE_0);

    /**
     * @brief SPI数据传输
     * @param tx_data 发送数据缓冲区
     * @param rx_data 接收数据缓冲区
     * @param len 数据长度
     * @return true 传输成功
     * @return false 传输失败
     */
    static bool transfer(const uint8_t* tx_data, uint8_t* rx_data, size_t len);

    /**
     * @brief SPI写入数据
     * @param data 要写入的数据
     * @param len 数据长度
     * @return true 写入成功
     * @return false 写入失败
     */
    static bool write(const uint8_t* data, size_t len);

    /**
     * @brief SPI读取数据
     * @param data 读取数据缓冲区
     * @param len 要读取的数据长度
     * @return true 读取成功
     * @return false 读取失败
     */
    static bool read(uint8_t* data, size_t len);

    /**
     * @brief 写入单个字节并读取响应
     * @param tx_byte 要发送的字节
     * @param rx_byte 接收的字节
     * @return true 传输成功
     * @return false 传输失败
     */
    static bool transferByte(uint8_t tx_byte, uint8_t& rx_byte);

    /**
     * @brief 写入单个字节
     * @param data 要写入的字节
     * @return true 写入成功
     * @return false 写入失败
     */
    static bool writeByte(uint8_t data);

    /**
     * @brief 读取单个字节
     * @param data 读取的字节
     * @return true 读取成功
     * @return false 读取失败
     */
    static bool readByte(uint8_t& data);

    /**
     * @brief 设置SPI时钟频率
     * @param speed 频率 (Hz)
     * @return true 设置成功
     * @return false 设置失败
     */
    static bool setSpeed(uint32_t speed);

    /**
     * @brief 设置SPI模式
     * @param mode SPI模式
     * @return true 设置成功
     * @return false 设置失败
     */
    static bool setMode(SPIMode mode);

    /**
     * @brief 设置数据位宽
     * @param bits 位宽 (通常为8)
     * @return true 设置成功
     * @return false 设置失败
     */
    static bool setBitsPerWord(uint8_t bits);

    /**
     * @brief 关闭SPI总线
     */
    static void close();

    /**
     * @brief 检查初始化状态
     * @return true 已初始化
     * @return false 未初始化
     */
    static bool isInitialized();

    /**
     * @brief 获取当前SPI配置
     * @param channel 通道号
     * @param speed 时钟频率
     * @param mode SPI模式
     */
    static void getConfig(int& channel, uint32_t& speed, SPIMode& mode);

private:
    static int spi_fd_;
    static int channel_;
    static uint32_t speed_;
    static SPIMode mode_;
    static bool initialized_;
};

} // namespace hal
} // namespace openexo

#endif // HAL_SPI_HAL_H
