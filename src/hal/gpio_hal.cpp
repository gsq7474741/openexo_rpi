#include "hal/gpio_hal.h"
#include <wiringPi.h>
#include <thread>
#include <chrono>
#include <iostream>

namespace openexo {
namespace hal {

bool GPIO_HAL::initialized_ = false;

bool GPIO_HAL::init() {
    if (initialized_) {
        return true;
    }
    
    // 初始化wiringPi库
    if (wiringPiSetup() == -1) {
        return false;
    }
    
    initialized_ = true;
    return true;
}

void GPIO_HAL::pinMode(int pin, PinMode mode) {
    if (!initialized_) {
        return;
    }
    
    switch (mode) {
        case PinMode::GPIO_INPUT:
            ::pinMode(pin, INPUT);
            break;
        case PinMode::GPIO_OUTPUT:
            ::pinMode(pin, OUTPUT);
            break;
        case PinMode::GPIO_PWM_OUTPUT:
            ::pinMode(pin, PWM_OUTPUT);
            break;
        case PinMode::GPIO_CLOCK_MODE:
            ::pinMode(pin, GPIO_CLOCK);
            break;
        default:
            ::pinMode(pin, INPUT);
            break;
    }
}

void GPIO_HAL::digitalWrite(int pin, PinState state) {
    if (!initialized_) {
        std::cerr << "GPIO_HAL: 未初始化" << std::endl;
        return;
    }
    
    int value = (state == PinState::GPIO_HIGH) ? HIGH : LOW;
    ::digitalWrite(pin, value);
}

PinState GPIO_HAL::digitalRead(int pin) {
    if (!initialized_) {
        return PinState::GPIO_LOW;
    }
    
    int value = ::digitalRead(pin);
    return (value == HIGH) ? PinState::GPIO_HIGH : PinState::GPIO_LOW;
}

void GPIO_HAL::pwmWrite(int pin, int value) {
    if (!initialized_) {
        return;
    }
    
    // 限制PWM值范围
    if (value < 0) value = 0;
    if (value > 1024) value = 1024;
    
    ::pwmWrite(pin, value);
}

void GPIO_HAL::pwmSetRange(unsigned int range) {
    if (!initialized_) {
        return;
    }
    
    ::pwmSetRange(range);
}

void GPIO_HAL::pwmSetClock(int divisor) {
    if (!initialized_) {
        return;
    }
    
    ::pwmSetClock(divisor);
}

uint16_t GPIO_HAL::analogRead(int channel) {
    // 这里需要通过SPI接口读取外部ADC（如MCP3008）
    // 暂时返回0，具体实现在ADC模块中
    return 0;
}

uint64_t GPIO_HAL::micros() {
    auto now = std::chrono::high_resolution_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::microseconds>(duration).count();
}

uint64_t GPIO_HAL::millis() {
    auto now = std::chrono::high_resolution_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
}

void GPIO_HAL::delayMicroseconds(uint64_t us) {
    if (us < 100) {
        // 对于很短的延时，使用wiringPi的delayMicroseconds
        ::delayMicroseconds(us);
    } else {
        // 对于较长的延时，使用std::this_thread::sleep_for
        std::this_thread::sleep_for(std::chrono::microseconds(us));
    }
}

void GPIO_HAL::delay(uint64_t ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

bool GPIO_HAL::isInitialized() {
    return initialized_;
}

} // namespace hal
} // namespace openexo
