/*
 * 新型电机测试程序 - 树莓派版本
 * 基于motor_doc.md协议的新电机驱动测试
 * 测试电流环、速度环、位置环等多种控制模式
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <cmath>
#include <iomanip>
#include "../include/motor/new_can_motor.h"
#include "../include/hal/can_hal.h"
#include "../include/hal/gpio_hal.h"
#include "../include/common/types.h"

using namespace openexo;
using namespace openexo::hal;

class NewMotorTest {
private:
    NewCANMotor* motor1;
    NewCANMotor* motor2;
    CAN_HAL* can_hal;
    
    bool motors_enabled;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point pattern_start_time;
    
    const int test_duration_ms = 30000;    // 30秒测试时间
    const int pattern_period_ms = 4000;    // 4秒周期
    const float velocity_amplitude = 50.0f; // 速度幅值 ±50RPM
    const float current_amplitude = 5.0f;   // 电流幅值 ±5A
    const float position_range = 180.0f;    // 位置范围 0~180°
    
public:
    NewMotorTest() : motors_enabled(false) {
        // 初始化CAN接口
        can_hal = new CAN_HAL();
        
        // 创建电机实例
        motor1 = new NewCANMotor(1, can_hal);
        motor2 = new NewCANMotor(2, can_hal);
    }
    
    ~NewMotorTest() {
        cleanup();
        delete motor1;
        delete motor2;
        delete can_hal;
    }
    
    bool initialize() {
        std::cout << "=== 新型CAN电机测试程序 ===" << std::endl;
        std::cout << "基于motor_doc.md协议规范" << std::endl;
        std::cout << "测试电机ID: 1, 2" << std::endl;
        std::cout << "测试时长: " << test_duration_ms/1000 << "秒" << std::endl;
        std::cout << std::endl;
        
        // 初始化CAN接口
        if (!can_hal->init("can0", 1000000)) {  // 1Mbps
            std::cerr << "CAN接口初始化失败！" << std::endl;
            return false;
        }
        
        // 初始化电机
        std::cout << "正在初始化电机..." << std::endl;
        if (!motor1->init()) {
            std::cerr << "电机1初始化失败！" << std::endl;
            return false;
        }
        
        if (!motor2->init()) {
            std::cerr << "电机2初始化失败！" << std::endl;
            return false;
        }
        
        std::cout << "电机初始化完成" << std::endl;
        return true;
    }
    
    void runTest() {
        start_time = std::chrono::steady_clock::now();
        pattern_start_time = start_time;
        
        std::cout << "\n=== 开始电机测试 ===" << std::endl;
        std::cout << "时间(s),模式,电机1目标,电机1反馈,电机2目标,电机2反馈" << std::endl;
        
        int test_phase = 0;  // 0:速度环, 1:电流环, 2:位置环
        
        while (true) {
            auto current_time = std::chrono::steady_clock::now();
            auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - start_time).count();
            
            // 检查是否超时
            if (elapsed_ms >= test_duration_ms) {
                std::cout << "\n测试完成，程序退出" << std::endl;
                break;
            }
            
            // 每10秒切换一种控制模式
            int new_phase = static_cast<int>(elapsed_ms / 10000) % 3;
            if (new_phase != test_phase) {
                test_phase = new_phase;
                switchTestMode(test_phase);
                pattern_start_time = current_time;
            }
            
            // 生成控制信号
            auto pattern_elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - pattern_start_time).count();
            
            generateControlSignals(test_phase, pattern_elapsed_ms);
            
            // 更新电机状态
            motor1->update();
            motor2->update();
            
            // 输出状态信息
            printStatus(elapsed_ms / 1000.0f, test_phase);
            
            // 控制循环频率
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }
    
private:
    void switchTestMode(int phase) {
        std::cout << "\n--- 切换测试模式 ---" << std::endl;
        
        switch (phase) {
            case 0:
                std::cout << "切换到速度环模式" << std::endl;
                motor1->setMode(NewMotorMode::VELOCITY_LOOP);
                motor2->setMode(NewMotorMode::VELOCITY_LOOP);
                motor1->setFeedbackMode(FeedbackMode::ACTIVE_10MS);
                motor2->setFeedbackMode(FeedbackMode::ACTIVE_10MS);
                break;
                
            case 1:
                std::cout << "切换到电流环模式" << std::endl;
                motor1->setMode(NewMotorMode::CURRENT_LOOP);
                motor2->setMode(NewMotorMode::CURRENT_LOOP);
                break;
                
            case 2:
                std::cout << "切换到位置环模式" << std::endl;
                motor1->setMode(NewMotorMode::POSITION_LOOP);
                motor2->setMode(NewMotorMode::POSITION_LOOP);
                break;
        }
        
        // 启用电机
        motor1->setEnabled(true);
        motor2->setEnabled(true);
        motors_enabled = true;
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    void generateControlSignals(int phase, int pattern_elapsed_ms) {
        if (!motors_enabled) return;
        
        float time_factor = static_cast<float>(pattern_elapsed_ms) / pattern_period_ms;
        float sin_wave = std::sin(2.0f * M_PI * time_factor);
        float cos_wave = std::cos(2.0f * M_PI * time_factor);
        
        switch (phase) {
            case 0: // 速度环测试
            {
                float velocity1 = velocity_amplitude * sin_wave;
                float velocity2 = velocity_amplitude * cos_wave;
                motor1->setTargetVelocity(velocity1);
                motor2->setTargetVelocity(velocity2);
                break;
            }
            
            case 1: // 电流环测试
            {
                float current1 = current_amplitude * sin_wave;
                float current2 = current_amplitude * cos_wave;
                motor1->setTargetCurrent(current1);
                motor2->setTargetCurrent(current2);
                break;
            }
            
            case 2: // 位置环测试
            {
                float position1 = position_range * (0.5f + 0.5f * sin_wave);
                float position2 = position_range * (0.5f + 0.5f * cos_wave);
                motor1->setTargetPosition(position1);
                motor2->setTargetPosition(position2);
                break;
            }
        }
    }
    
    void printStatus(float time_s, int phase) {
        const char* mode_names[] = {"速度环", "电流环", "位置环"};
        
        std::cout << std::fixed << std::setprecision(2) << time_s << ","
                  << mode_names[phase] << ",";
        
        switch (phase) {
            case 0: // 速度环
                std::cout << motor1->getCurrentVelocity() << ","
                          << motor1->getCurrentVelocity() << ","
                          << motor2->getCurrentVelocity() << ","
                          << motor2->getCurrentVelocity();
                break;
                
            case 1: // 电流环
                std::cout << motor1->getCurrentCurrent() << ","
                          << motor1->getCurrentCurrent() << ","
                          << motor2->getCurrentCurrent() << ","
                          << motor2->getCurrentCurrent();
                break;
                
            case 2: // 位置环
                std::cout << motor1->getCurrentPosition() << ","
                          << motor1->getCurrentPosition() << ","
                          << motor2->getCurrentPosition() << ","
                          << motor2->getCurrentPosition();
                break;
        }
        
        std::cout << std::endl;
        
        // 每5秒输出一次详细状态
        if (static_cast<int>(time_s) % 5 == 0 && 
            static_cast<int>(time_s * 10) % 50 == 0) {
            printDetailedStatus();
        }
    }
    
    void printDetailedStatus() {
        std::cout << "\n--- 详细状态 ---" << std::endl;
        
        auto state1 = motor1->getState();
        auto state2 = motor2->getState();
        
        std::cout << "电机1: 模式=" << static_cast<int>(motor1->getCurrentMode())
                  << " 启用=" << (state1.is_enabled ? "是" : "否")
                  << " 故障码=" << motor1->getFaultCode()
                  << " 温度=" << motor1->getTemperature() << "°C" << std::endl;
                  
        std::cout << "电机2: 模式=" << static_cast<int>(motor2->getCurrentMode())
                  << " 启用=" << (state2.is_enabled ? "是" : "否")
                  << " 故障码=" << motor2->getFaultCode()
                  << " 温度=" << motor2->getTemperature() << "°C" << std::endl;
        std::cout << std::endl;
    }
    
    void cleanup() {
        if (motors_enabled) {
            std::cout << "正在停止电机..." << std::endl;
            motor1->setEnabled(false);
            motor2->setEnabled(false);
            motors_enabled = false;
        }
        
        if (can_hal) {
            can_hal->close();
        }
    }
};

int main() {
    std::cout << "新型CAN电机测试程序" << std::endl;
    std::cout << "注意：请确保CAN总线已正确配置并连接电机" << std::endl;
    std::cout << "程序将测试电流环、速度环、位置环三种模式" << std::endl;
    
    NewMotorTest test;
    
    if (!test.initialize()) {
        std::cerr << "初始化失败！" << std::endl;
        return -1;
    }
    
    try {
        test.runTest();
    } catch (const std::exception& e) {
        std::cerr << "测试过程中发生异常: " << e.what() << std::endl;
        return -1;
    }
    
    std::cout << "测试程序正常结束" << std::endl;
    return 0;
}
