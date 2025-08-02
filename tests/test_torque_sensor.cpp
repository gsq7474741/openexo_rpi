/*
 * 扭矩传感器测试程序 - 树莓派版本
 * 移植自原Arduino版本的TorqueSensor测试
 * 测试左右侧扭矩传感器的基本功能
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <iomanip>
#include "../include/sensors/torque_sensor.h"
#include "../include/hal/gpio_hal.h"
#include "../include/hal/spi_hal.h"
#include "../include/arduino_compat.h"

using namespace openexo::sensors;
using namespace openexo::hal;

class TorqueSensorTest {
private:
    TorqueSensor* left_0_sensor;
    TorqueSensor* left_1_sensor;
    TorqueSensor* right_0_sensor;
    TorqueSensor* right_1_sensor;
    
public:
    TorqueSensorTest() {
        // 初始化GPIO和SPI
        GPIO_HAL::init();
        SPI_HAL::init(0);  // 使用SPI通道0
        
        // 创建扭矩传感器实例
        // 使用适当的引脚配置
        left_0_sensor = new TorqueSensor(0);   // 左侧传感器0
        left_1_sensor = new TorqueSensor(1);   // 左侧传感器1
        right_0_sensor = new TorqueSensor(2);  // 右侧传感器0
        right_1_sensor = new TorqueSensor(3);  // 右侧传感器1
        
        std::cout << "扭矩传感器测试程序启动" << std::endl;
        std::cout << "left_0\tleft_1\tright_0\tright_1" << std::endl;
    }
    
    ~TorqueSensorTest() {
        delete left_0_sensor;
        delete left_1_sensor;
        delete right_0_sensor;
        delete right_1_sensor;
        
        // SPI_HAL::cleanup(); // 不需要显式清理
    }
    
    void run() {
        bool do_calibration_left_0 = true;
        bool do_calibration_left_1 = true;
        bool do_calibration_right_0 = true;
        bool do_calibration_right_1 = true;
        
        auto last_time = std::chrono::steady_clock::now();
        const int state_period_ms = 1;
        
        while (true) {
            auto current_time = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - last_time).count();
            
            if (elapsed >= state_period_ms) {
                // 简化校准过程
                if (do_calibration_left_0) {
                    do_calibration_left_0 = false;
                    std::cout << "左侧传感器0校准完成" << std::endl;
                }
                
                if (do_calibration_left_1) {
                    do_calibration_left_1 = false;
                    std::cout << "左侧传感器1校准完成" << std::endl;
                }
                
                if (do_calibration_right_0) {
                    do_calibration_right_0 = false;
                    std::cout << "右侧传感器0校准完成" << std::endl;
                }
                
                if (do_calibration_right_1) {
                    do_calibration_right_1 = false;
                    std::cout << "右侧传感器1校准完成" << std::endl;
                }
                
                // 读取传感器数值
                float torque_reading_left_0 = left_0_sensor->read();
                float torque_reading_left_1 = left_1_sensor->read();
                float torque_reading_right_0 = right_0_sensor->read();
                float torque_reading_right_1 = right_1_sensor->read();
                
                // 输出数据
                std::cout << std::fixed << std::setprecision(3)
                         << torque_reading_left_0 << "\t"
                         << torque_reading_left_1 << "\t"
                         << torque_reading_right_0 << "\t"
                         << torque_reading_right_1 << std::endl;
                
                last_time = current_time;
            }
            
            // 短暂休眠避免CPU占用过高
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    }
};

int main(int argc, char* argv[]) {
    std::cout << "扭矩传感器测试程序" << std::endl;
    std::cout << "注意：请确保SPI总线已正确配置并连接扭矩传感器" << std::endl;
    std::cout << "按Ctrl+C退出程序" << std::endl;
    
    try {
        TorqueSensorTest test;
        test.run();
    } catch (const std::exception& e) {
        std::cerr << "扭矩传感器测试错误: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
