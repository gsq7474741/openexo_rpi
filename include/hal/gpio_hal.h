#ifndef HAL_GPIO_HAL_H
#define HAL_GPIO_HAL_H

#include <cstdint>

namespace openexo {
namespace hal {

// 引脚模式枚举
enum class PinMode {
    GPIO_INPUT = 0,
    GPIO_OUTPUT = 1,
    GPIO_PWM_OUTPUT = 2,
    GPIO_CLOCK_MODE = 3
};

// 引脚状态枚举
enum class PinState {
    GPIO_LOW = 0,
    GPIO_HIGH = 1
};

/**
 * @brief GPIO硬件抽象层
 * 提供统一的GPIO操作接口，底层使用wiringPi库
 */
class GPIO_HAL {
public:
    /**
     * @brief 初始化GPIO系统
     * @return true 初始化成功
     * @return false 初始化失败
     */
    static bool init();

    /**
     * @brief 设置引脚模式
     * @param pin 引脚号（wiringPi编号）
     * @param mode 引脚模式
     */
    static void pinMode(int pin, PinMode mode);

    /**
     * @brief 数字写入
     * @param pin 引脚号
     * @param state 输出电平
     */
    static void digitalWrite(int pin, PinState state);

    /**
     * @brief 数字读取
     * @param pin 引脚号
     * @return PinState 当前电平
     */
    static PinState digitalRead(int pin);

    /**
     * @brief PWM输出
     * @param pin 引脚号
     * @param value PWM值 (0-1024)
     */
    static void pwmWrite(int pin, int value);

    /**
     * @brief 设置PWM范围
     * @param range PWM范围值
     */
    static void pwmSetRange(unsigned int range);

    /**
     * @brief 设置PWM时钟分频
     * @param divisor 分频值
     */
    static void pwmSetClock(int divisor);

    /**
     * @brief 模拟读取（通过外部ADC）
     * @param channel ADC通道
     * @return uint16_t ADC值
     */
    static uint16_t analogRead(int channel);

    /**
     * @brief 获取系统时间（微秒）
     * @return uint64_t 时间戳
     */
    static uint64_t micros();

    /**
     * @brief 获取系统时间（毫秒）
     * @return uint64_t 时间戳
     */
    static uint64_t millis();

    /**
     * @brief 延时（微秒）
     * @param us 延时时间
     */
    static void delayMicroseconds(uint64_t us);

    /**
     * @brief 延时（毫秒）
     * @param ms 延时时间
     */
    static void delay(uint64_t ms);

    /**
     * @brief 检查初始化状态
     * @return true 已初始化
     * @return false 未初始化
     */
    static bool isInitialized();

private:
    static bool initialized_;
};

} // namespace hal
} // namespace openexo

#endif // HAL_GPIO_HAL_H
