#ifndef SENSORS_ADC_MCP3008_H
#define SENSORS_ADC_MCP3008_H

#include <cstdint>

namespace openexo {
namespace sensors {

/**
 * @brief MCP3008 ADC芯片驱动
 * 
 * MCP3008是一个8通道10位ADC，通过SPI接口通信
 * 用于替代Arduino的模拟输入功能
 */
class MCP3008_ADC {
public:
    /**
     * @brief 初始化MCP3008
     * @param spi_channel SPI通道号
     * @param cs_pin 片选引脚
     * @param vref 参考电压 (V)
     * @return true 初始化成功
     * @return false 初始化失败
     */
    static bool init(int spi_channel = 0, int cs_pin = 8, float vref = 3.3);

    /**
     * @brief 读取指定通道的原始ADC值
     * @param channel 通道号 (0-7)
     * @return uint16_t ADC值 (0-1023)
     */
    static uint16_t readChannel(int channel);

    /**
     * @brief 读取指定通道的电压值
     * @param channel 通道号 (0-7)
     * @return float 电压值 (V)
     */
    static float readVoltage(int channel);

    /**
     * @brief 读取指定通道的电压值（指定参考电压）
     * @param channel 通道号 (0-7)
     * @param vref 参考电压 (V)
     * @return float 电压值 (V)
     */
    static float readVoltage(int channel, float vref);

    /**
     * @brief 读取所有通道的ADC值
     * @param values 存储8个通道ADC值的数组
     */
    static void readAllChannels(uint16_t values[8]);

    /**
     * @brief 设置参考电压
     * @param vref 参考电压 (V)
     */
    static void setVref(float vref);

    /**
     * @brief 获取参考电压
     * @return float 参考电压 (V)
     */
    static float getVref();

    /**
     * @brief 检查初始化状态
     * @return true 已初始化
     * @return false 未初始化
     */
    static bool isInitialized();

    /**
     * @brief 关闭ADC
     */
    static void close();

private:
    static bool initialized_;
    static int spi_channel_;
    static int cs_pin_;
    static float vref_;

    /**
     * @brief 通过SPI读取ADC值
     * @param channel 通道号
     * @return uint16_t ADC值
     */
    static uint16_t spiReadChannel(int channel);
};

} // namespace sensors
} // namespace openexo

#endif // SENSORS_ADC_MCP3008_H
