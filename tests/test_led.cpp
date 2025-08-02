/*
 * LED状态指示灯测试程序 - 树莓派版本
 * 移植自原Arduino版本的StatusLed测试
 * 测试RGB状态LED的基本功能
 */

#include <iostream>
#include <chrono>
#include <thread>
#include "../include/hal/gpio_hal.h"
#include "../include/arduino_compat.h"

using namespace openexo::hal;

class LEDTest {
private:
    int red_pin;
    int green_pin;
    int blue_pin;
    
public:
    LEDTest(int r_pin = 18, int g_pin = 19, int b_pin = 20) 
        : red_pin(r_pin), green_pin(g_pin), blue_pin(b_pin) {
        
        // 初始化GPIO
        GPIO_HAL::init();
        
        // 设置LED引脚为输出模式
        GPIO_HAL::pinMode(red_pin, openexo::hal::PinMode::GPIO_OUTPUT);
        GPIO_HAL::pinMode(green_pin, openexo::hal::PinMode::GPIO_OUTPUT);
        GPIO_HAL::pinMode(blue_pin, openexo::hal::PinMode::GPIO_OUTPUT);
        
        // 初始状态关闭所有LED
        GPIO_HAL::digitalWrite(red_pin, openexo::hal::PinState::GPIO_LOW);
        GPIO_HAL::digitalWrite(green_pin, openexo::hal::PinState::GPIO_LOW);
        GPIO_HAL::digitalWrite(blue_pin, openexo::hal::PinState::GPIO_LOW);
        
        std::cout << "LED测试程序启动" << std::endl;
        std::cout << "红色引脚: " << red_pin << std::endl;
        std::cout << "绿色引脚: " << green_pin << std::endl;
        std::cout << "蓝色引脚: " << blue_pin << std::endl;
    }
    
    ~LEDTest() {
        // 关闭所有LED
        GPIO_HAL::digitalWrite(red_pin, openexo::hal::PinState::GPIO_LOW);
        GPIO_HAL::digitalWrite(green_pin, openexo::hal::PinState::GPIO_LOW);
        GPIO_HAL::digitalWrite(blue_pin, openexo::hal::PinState::GPIO_LOW);
        
        // GPIO_HAL::cleanup(); // 不需要显式清理
    }
    
    void setColor(bool red, bool green, bool blue) {
        GPIO_HAL::digitalWrite(red_pin, red ? openexo::hal::PinState::GPIO_HIGH : openexo::hal::PinState::GPIO_LOW);
        GPIO_HAL::digitalWrite(green_pin, green ? openexo::hal::PinState::GPIO_HIGH : openexo::hal::PinState::GPIO_LOW);
        GPIO_HAL::digitalWrite(blue_pin, blue ? openexo::hal::PinState::GPIO_HIGH : openexo::hal::PinState::GPIO_LOW);
    }
    
    void run() {
        const int delay_ms = 1000;  // 1秒间隔
        
        std::cout << "开始LED测试序列..." << std::endl;
        
        while (true) {
            // 红色
            std::cout << "红色LED" << std::endl;
            setColor(true, false, false);
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
            
            // 绿色
            std::cout << "绿色LED" << std::endl;
            setColor(false, true, false);
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
            
            // 蓝色
            std::cout << "蓝色LED" << std::endl;
            setColor(false, false, true);
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
            
            // 黄色 (红+绿)
            std::cout << "黄色LED (红+绿)" << std::endl;
            setColor(true, true, false);
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
            
            // 紫色 (红+蓝)
            std::cout << "紫色LED (红+蓝)" << std::endl;
            setColor(true, false, true);
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
            
            // 青色 (绿+蓝)
            std::cout << "青色LED (绿+蓝)" << std::endl;
            setColor(false, true, true);
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
            
            // 白色 (红+绿+蓝)
            std::cout << "白色LED (红+绿+蓝)" << std::endl;
            setColor(true, true, true);
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
            
            // 关闭
            std::cout << "关闭LED" << std::endl;
            setColor(false, false, false);
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
        }
    }
};

int main(int argc, char* argv[]) {
    int red_pin = 18, green_pin = 19, blue_pin = 20;
    
    // 解析命令行参数
    if (argc >= 4) {
        red_pin = std::atoi(argv[1]);
        green_pin = std::atoi(argv[2]);
        blue_pin = std::atoi(argv[3]);
    }
    
    std::cout << "RGB LED测试程序" << std::endl;
    std::cout << "使用引脚: 红(" << red_pin << ") 绿(" << green_pin << ") 蓝(" << blue_pin << ")" << std::endl;
    std::cout << "按Ctrl+C退出程序" << std::endl;
    
    try {
        LEDTest test(red_pin, green_pin, blue_pin);
        test.run();
    } catch (const std::exception& e) {
        std::cerr << "LED测试错误: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
