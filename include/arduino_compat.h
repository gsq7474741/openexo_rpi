#ifndef ARDUINO_COMPAT_H
#define ARDUINO_COMPAT_H

/**
 * @file arduino_compat.h
 * @brief Arduino兼容层 - 提供与Arduino API兼容的接口
 * 
 * 这个文件提供了与原始Arduino代码兼容的API，使得原有的上层代码
 * 可以在树莓派上运行而无需大量修改。
 */

// 必须在其他包含之前包含C++标准库
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cstdint>

#include "hal/gpio_hal.h"
#include "hal/i2c_hal.h"
#include "hal/spi_hal.h"

// Arduino常量定义
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define PWM_OUTPUT 2

// 模拟引脚定义（映射到MCP3008的通道）
#define A0  0
#define A1  1
#define A2  2
#define A3  3
#define A4  4
#define A5  5
#define A6  6
#define A7  7
#define A8  8
#define A9  9
#define A10 10
#define A11 11
#define A12 12
#define A13 13
#define A14 14
#define A15 15
#define A16 16
#define A17 17

// 树莓派GPIO引脚映射（wiringPi编号）
namespace rpi_pins {
    // 数字引脚映射
    constexpr int digital_pin_map[] = {
        8,  // 0  -> GPIO 8  (SPI CE0)
        9,  // 1  -> GPIO 9  (SPI CE1)
        7,  // 2  -> GPIO 7  (SPI CLK)
        0,  // 3  -> GPIO 0  (SDA)
        2,  // 4  -> GPIO 2  (SCL)
        3,  // 5  -> GPIO 3
        12, // 6  -> GPIO 12 (PWM)
        13, // 7  -> GPIO 13 (PWM)
        14, // 8  -> GPIO 14
        15, // 9  -> GPIO 15
        16, // 10 -> GPIO 16
        1,  // 11 -> GPIO 1
        4,  // 12 -> GPIO 4
        5,  // 13 -> GPIO 5
        6,  // 14 -> GPIO 6
        10, // 15 -> GPIO 10
        11, // 16 -> GPIO 11
        21, // 17 -> GPIO 21
        22, // 18 -> GPIO 22
        23, // 19 -> GPIO 23
        24, // 20 -> GPIO 24
        25, // 21 -> GPIO 25
        26, // 22 -> GPIO 26
        27, // 23 -> GPIO 27
        28, // 24 -> GPIO 28
        29, // 25 -> GPIO 29
        30, // 26 -> GPIO 30
        31  // 27 -> GPIO 31
    };
    
    constexpr int getPhysicalPin(int arduino_pin) {
        if (arduino_pin >= 0 && arduino_pin < sizeof(digital_pin_map)/sizeof(digital_pin_map[0])) {
            return digital_pin_map[arduino_pin];
        }
        return arduino_pin; // 如果超出范围，直接返回原值
    }
}

// Arduino兼容函数声明
extern "C" {
    
/**
 * @brief 设置引脚模式（Arduino兼容）
 * @param pin 引脚号
 * @param mode 模式 (INPUT, OUTPUT, PWM_OUTPUT)
 */
void pinMode(int pin, int mode);

/**
 * @brief 数字写入（Arduino兼容）
 * @param pin 引脚号
 * @param value 值 (HIGH, LOW)
 */
void digitalWrite(int pin, int value);

/**
 * @brief 数字读取（Arduino兼容）
 * @param pin 引脚号
 * @return int 读取值 (HIGH, LOW)
 */
int digitalRead(int pin);

/**
 * @brief 模拟读取（Arduino兼容）
 * @param pin 模拟引脚号 (A0-A17)
 * @return int 模拟值 (0-1023)
 */
int analogRead(int pin);

/**
 * @brief PWM写入（Arduino兼容）
 * @param pin 引脚号
 * @param value PWM值 (0-255)
 */
void analogWrite(int pin, int value);

/**
 * @brief 延时（毫秒）（Arduino兼容）
 * @param ms 延时时间
 */
void delay(unsigned long ms);

/**
 * @brief 延时（微秒）（Arduino兼容）
 * @param us 延时时间
 */
void delayMicroseconds(unsigned int us);

/**
 * @brief 获取运行时间（毫秒）（Arduino兼容）
 * @return unsigned long 运行时间
 */
unsigned long millis();

/**
 * @brief 获取运行时间（微秒）（Arduino兼容）
 * @return unsigned long 运行时间
 */
unsigned long micros();

} // extern "C"

// Wire库兼容类
class WireClass {
public:
    void begin();
    void begin(uint8_t address);
    void beginTransmission(uint8_t address);
    uint8_t endTransmission();
    uint8_t endTransmission(uint8_t stop);
    uint8_t requestFrom(uint8_t address, uint8_t quantity);
    uint8_t requestFrom(uint8_t address, uint8_t quantity, uint8_t stop);
    
    size_t write(uint8_t data);
    size_t write(const uint8_t* data, size_t length);
    int available();
    int read();
    int peek();
    void flush();
    
    void setClock(uint32_t frequency);
    
private:
    uint8_t tx_address_;
    uint8_t tx_buffer_[32];
    uint8_t tx_buffer_index_;
    uint8_t rx_buffer_[32];
    uint8_t rx_buffer_index_;
    uint8_t rx_buffer_length_;
};

extern WireClass Wire;

// SPI库兼容类
class SPISettings {
public:
    SPISettings(uint32_t clock, uint8_t bitOrder, uint8_t dataMode)
        : clock_(clock), bit_order_(bitOrder), data_mode_(dataMode) {}
    
    uint32_t getClock() const { return clock_; }
    uint8_t getBitOrder() const { return bit_order_; }
    uint8_t getDataMode() const { return data_mode_; }
    
private:
    uint32_t clock_;
    uint8_t bit_order_;
    uint8_t data_mode_;
};

class SPIClass {
public:
    void begin();
    void end();
    void beginTransaction(SPISettings settings);
    void endTransaction();
    uint8_t transfer(uint8_t data);
    void transfer(void* buf, size_t count);
    void setBitOrder(uint8_t bitOrder);
    void setDataMode(uint8_t dataMode);
    void setClockDivider(uint8_t clockDiv);
    
private:
    bool in_transaction_;
    SPISettings current_settings_;
};

extern SPIClass SPI;

// Serial类兼容
class SerialClass {
public:
    void begin(unsigned long baud);
    void end();
    int available();
    int read();
    int peek();
    void flush();
    size_t write(uint8_t data);
    size_t write(const uint8_t* buffer, size_t size);
    size_t print(const char* str);
    size_t print(int value);
    size_t print(unsigned int value);
    size_t print(long value);
    size_t print(unsigned long value);
    size_t print(double value, int digits = 2);
    size_t println(const char* str);
    size_t println(int value);
    size_t println(unsigned int value);
    size_t println(long value);
    size_t println(unsigned long value);
    size_t println(double value, int digits = 2);
    size_t println();
    
    operator bool() { return true; } // 总是返回true，表示串口可用
};

extern SerialClass Serial;

// 其他Arduino常用定义
#define MSBFIRST 1
#define LSBFIRST 0
#define SPI_MODE0 0x00
#define SPI_MODE1 0x04
#define SPI_MODE2 0x08
#define SPI_MODE3 0x0C

// 数学函数
#ifndef PI
#define PI 3.1415926535897932384626433832795
#endif

#ifndef TWO_PI
#define TWO_PI 6.283185307179586476925286766559
#endif

#ifndef HALF_PI
#define HALF_PI 1.5707963267948966192313216916398
#endif

// 位操作宏
#define bit(b) (1UL << (b))
#define bitRead(value, bit) (((value) >> (bit)) & 0x01)
#define bitSet(value, bit) ((value) |= (1UL << (bit)))
#define bitClear(value, bit) ((value) &= ~(1UL << (bit)))
#define bitWrite(value, bit, bitvalue) (bitvalue ? bitSet(value, bit) : bitClear(value, bit))

// 数学函数（使用内联函数避免宏冲突）
inline int arduino_min(int a, int b) { return (a < b) ? a : b; }
inline float arduino_min(float a, float b) { return (a < b) ? a : b; }
inline int arduino_max(int a, int b) { return (a > b) ? a : b; }
inline float arduino_max(float a, float b) { return (a > b) ? a : b; }
inline int arduino_abs(int x) { return (x > 0) ? x : -x; }
inline float arduino_abs(float x) { return (x > 0) ? x : -x; }
#define constrain(amt,low,high) ((amt)<(low)?(low):((amt)>(high)?(high):(amt)))
#define arduino_round(x) ((x)>=0?(long)((x)+0.5):(long)((x)-0.5))
#define radians(deg) ((deg)*DEG_TO_RAD)
#define degrees(rad) ((rad)*RAD_TO_DEG)
#define sq(x) ((x)*(x))

#define DEG_TO_RAD 0.017453292519943295769236907684886
#define RAD_TO_DEG 57.295779513082320876798154814105

// 随机数函数
long random(long max);
long random(long min, long max);
void randomSeed(unsigned long seed);

// 映射函数
long map(long x, long in_min, long in_max, long out_min, long out_max);

#endif // ARDUINO_COMPAT_H
