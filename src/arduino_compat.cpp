#include "arduino_compat.h"
#include "hal/gpio_hal.h"
#include "hal/i2c_hal.h"
#include "hal/spi_hal.h"
#include "sensors/adc_mcp3008.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <cmath>

using namespace openexo::hal;

// 全局对象实例
WireClass Wire;
SPIClass SPI;
SerialClass Serial;

// 静态变量
static bool arduino_compat_initialized = false;
static uint64_t start_time = 0;

// 初始化函数
static void ensureInitialized() {
    if (!arduino_compat_initialized) {
        GPIO_HAL::init();
        I2C_HAL::init();
        SPI_HAL::init(0); // 使用SPI通道0
        start_time = GPIO_HAL::micros();
        arduino_compat_initialized = true;
        
        // 初始化随机数种子
        srand(time(nullptr));
    }
}

// Arduino兼容函数实现
extern "C" {

void pinMode(int pin, int mode) {
    ensureInitialized();
    
    int physical_pin = rpi_pins::getPhysicalPin(pin);
    openexo::hal::PinMode hal_mode;
    
    switch (mode) {
        case INPUT:
            hal_mode = openexo::hal::PinMode::INPUT;
            break;
        case OUTPUT:
            hal_mode = openexo::hal::PinMode::OUTPUT;
            break;
        case PWM_OUTPUT:
            hal_mode = openexo::hal::PinMode::PWM_OUTPUT;
            break;
        default:
            hal_mode = openexo::hal::PinMode::INPUT;
            break;
    }
    
    GPIO_HAL::pinMode(physical_pin, hal_mode);
}

void digitalWrite(int pin, int value) {
    ensureInitialized();
    
    int physical_pin = rpi_pins::getPhysicalPin(pin);
    openexo::hal::PinState state = (value == HIGH) ? 
        openexo::hal::PinState::HIGH : openexo::hal::PinState::LOW;
    
    GPIO_HAL::digitalWrite(physical_pin, state);
}

int digitalRead(int pin) {
    ensureInitialized();
    
    int physical_pin = rpi_pins::getPhysicalPin(pin);
    openexo::hal::PinState state = GPIO_HAL::digitalRead(physical_pin);
    
    return (state == openexo::hal::PinState::HIGH) ? HIGH : LOW;
}

int analogRead(int pin) {
    ensureInitialized();
    
    // 通过MCP3008 ADC读取模拟值
    // 这里需要实现MCP3008的接口
    // 暂时返回模拟值，具体实现在MCP3008模块中
    if (pin >= A0 && pin <= A17) {
        int channel = pin - A0;
        // TODO: 调用MCP3008的读取函数
        // return MCP3008_ADC::readChannel(channel);
        return 0; // 临时返回0
    }
    return 0;
}

void analogWrite(int pin, int value) {
    ensureInitialized();
    
    int physical_pin = rpi_pins::getPhysicalPin(pin);
    
    // 将Arduino的0-255范围映射到wiringPi的0-1024范围
    int pwm_value = map(value, 0, 255, 0, 1024);
    GPIO_HAL::pwmWrite(physical_pin, pwm_value);
}

void delay(unsigned long ms) {
    GPIO_HAL::delay(ms);
}

void delayMicroseconds(unsigned int us) {
    GPIO_HAL::delayMicroseconds(us);
}

unsigned long millis() {
    ensureInitialized();
    return (GPIO_HAL::micros() - start_time) / 1000;
}

unsigned long micros() {
    ensureInitialized();
    return GPIO_HAL::micros() - start_time;
}

} // extern "C"

// WireClass实现
void WireClass::begin() {
    I2C_HAL::init();
}

void WireClass::begin(uint8_t address) {
    // 作为从设备模式，暂时不实现
    I2C_HAL::init();
}

void WireClass::beginTransmission(uint8_t address) {
    tx_address_ = address;
    tx_buffer_index_ = 0;
}

uint8_t WireClass::endTransmission() {
    return endTransmission(true);
}

uint8_t WireClass::endTransmission(uint8_t stop) {
    if (tx_buffer_index_ == 0) {
        return 4; // 没有数据发送
    }
    
    // 发送数据，第一个字节作为寄存器地址
    uint8_t reg_addr = tx_buffer_[0];
    bool success = false;
    
    if (tx_buffer_index_ == 1) {
        // 只有寄存器地址，没有数据
        success = I2C_HAL::read(tx_address_, reg_addr, nullptr, 0);
    } else {
        // 有数据要写入
        success = I2C_HAL::write(tx_address_, reg_addr, &tx_buffer_[1], tx_buffer_index_ - 1);
    }
    
    tx_buffer_index_ = 0;
    return success ? 0 : 2; // 0=成功, 2=地址NACK
}

uint8_t WireClass::requestFrom(uint8_t address, uint8_t quantity) {
    return requestFrom(address, quantity, true);
}

uint8_t WireClass::requestFrom(uint8_t address, uint8_t quantity, uint8_t stop) {
    if (quantity > sizeof(rx_buffer_)) {
        quantity = sizeof(rx_buffer_);
    }
    
    // 这里需要知道寄存器地址，暂时使用0
    bool success = I2C_HAL::read(address, 0, rx_buffer_, quantity);
    
    if (success) {
        rx_buffer_length_ = quantity;
        rx_buffer_index_ = 0;
        return quantity;
    } else {
        rx_buffer_length_ = 0;
        rx_buffer_index_ = 0;
        return 0;
    }
}

size_t WireClass::write(uint8_t data) {
    if (tx_buffer_index_ < sizeof(tx_buffer_)) {
        tx_buffer_[tx_buffer_index_++] = data;
        return 1;
    }
    return 0;
}

size_t WireClass::write(const uint8_t* data, size_t length) {
    size_t written = 0;
    for (size_t i = 0; i < length && tx_buffer_index_ < sizeof(tx_buffer_); i++) {
        tx_buffer_[tx_buffer_index_++] = data[i];
        written++;
    }
    return written;
}

int WireClass::available() {
    return rx_buffer_length_ - rx_buffer_index_;
}

int WireClass::read() {
    if (rx_buffer_index_ < rx_buffer_length_) {
        return rx_buffer_[rx_buffer_index_++];
    }
    return -1;
}

int WireClass::peek() {
    if (rx_buffer_index_ < rx_buffer_length_) {
        return rx_buffer_[rx_buffer_index_];
    }
    return -1;
}

void WireClass::flush() {
    // 对于I2C，flush通常不需要做什么
}

void WireClass::setClock(uint32_t frequency) {
    I2C_HAL::setClockFrequency(frequency);
}

// SPIClass实现
void SPIClass::begin() {
    SPI_HAL::init(0); // 使用SPI通道0
    in_transaction_ = false;
}

void SPIClass::end() {
    SPI_HAL::close();
}

void SPIClass::beginTransaction(SPISettings settings) {
    current_settings_ = settings;
    SPI_HAL::setSpeed(settings.getClock());
    
    // 映射Arduino SPI模式到HAL模式
    openexo::hal::SPIMode hal_mode;
    switch (settings.getDataMode()) {
        case SPI_MODE0: hal_mode = openexo::hal::SPIMode::MODE_0; break;
        case SPI_MODE1: hal_mode = openexo::hal::SPIMode::MODE_1; break;
        case SPI_MODE2: hal_mode = openexo::hal::SPIMode::MODE_2; break;
        case SPI_MODE3: hal_mode = openexo::hal::SPIMode::MODE_3; break;
        default: hal_mode = openexo::hal::SPIMode::MODE_0; break;
    }
    SPI_HAL::setMode(hal_mode);
    
    in_transaction_ = true;
}

void SPIClass::endTransaction() {
    in_transaction_ = false;
}

uint8_t SPIClass::transfer(uint8_t data) {
    uint8_t received;
    SPI_HAL::transferByte(data, received);
    return received;
}

void SPIClass::transfer(void* buf, size_t count) {
    uint8_t* buffer = static_cast<uint8_t*>(buf);
    SPI_HAL::transfer(buffer, buffer, count);
}

void SPIClass::setBitOrder(uint8_t bitOrder) {
    // wiringPi默认使用MSB first，这里暂时不实现位序设置
}

void SPIClass::setDataMode(uint8_t dataMode) {
    openexo::hal::SPIMode hal_mode;
    switch (dataMode) {
        case SPI_MODE0: hal_mode = openexo::hal::SPIMode::MODE_0; break;
        case SPI_MODE1: hal_mode = openexo::hal::SPIMode::MODE_1; break;
        case SPI_MODE2: hal_mode = openexo::hal::SPIMode::MODE_2; break;
        case SPI_MODE3: hal_mode = openexo::hal::SPIMode::MODE_3; break;
        default: hal_mode = openexo::hal::SPIMode::MODE_0; break;
    }
    SPI_HAL::setMode(hal_mode);
}

void SPIClass::setClockDivider(uint8_t clockDiv) {
    // 根据分频器计算频率，假设基础频率为8MHz
    uint32_t frequency = 8000000 / clockDiv;
    SPI_HAL::setSpeed(frequency);
}

// SerialClass实现
void SerialClass::begin(unsigned long baud) {
    // 串口已经由系统初始化，这里不需要做什么
}

void SerialClass::end() {
    // 不关闭系统串口
}

int SerialClass::available() {
    // 简化实现，总是返回0
    return 0;
}

int SerialClass::read() {
    return std::cin.get();
}

int SerialClass::peek() {
    return std::cin.peek();
}

void SerialClass::flush() {
    std::cout.flush();
}

size_t SerialClass::write(uint8_t data) {
    std::cout.put(data);
    return 1;
}

size_t SerialClass::write(const uint8_t* buffer, size_t size) {
    std::cout.write(reinterpret_cast<const char*>(buffer), size);
    return size;
}

size_t SerialClass::print(const char* str) {
    std::cout << str;
    return strlen(str);
}

size_t SerialClass::print(int value) {
    std::cout << value;
    return 1;
}

size_t SerialClass::print(unsigned int value) {
    std::cout << value;
    return 1;
}

size_t SerialClass::print(long value) {
    std::cout << value;
    return 1;
}

size_t SerialClass::print(unsigned long value) {
    std::cout << value;
    return 1;
}

size_t SerialClass::print(double value, int digits) {
    std::cout << std::fixed << std::setprecision(digits) << value;
    return 1;
}

size_t SerialClass::println(const char* str) {
    std::cout << str << std::endl;
    return strlen(str) + 1;
}

size_t SerialClass::println(int value) {
    std::cout << value << std::endl;
    return 1;
}

size_t SerialClass::println(unsigned int value) {
    std::cout << value << std::endl;
    return 1;
}

size_t SerialClass::println(long value) {
    std::cout << value << std::endl;
    return 1;
}

size_t SerialClass::println(unsigned long value) {
    std::cout << value << std::endl;
    return 1;
}

size_t SerialClass::println(double value, int digits) {
    std::cout << std::fixed << std::setprecision(digits) << value << std::endl;
    return 1;
}

size_t SerialClass::println() {
    std::cout << std::endl;
    return 1;
}

// 工具函数实现
long random(long max) {
    return rand() % max;
}

long random(long min, long max) {
    return min + (rand() % (max - min));
}

void randomSeed(unsigned long seed) {
    srand(seed);
}

long map(long x, long in_min, long in_max, long out_min, long out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
