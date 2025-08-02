/*
 * 电机测试程序 - 树莓派版本
 * 移植自原Arduino版本的Motor测试
 * 测试CAN电机的基本功能，包括使能、零位设置和正弦波扭矩控制
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <cmath>
#include <iomanip>
#include "../include/motor/can_motor.h"
#include "../include/hal/can_hal.h"
#include "../include/hal/gpio_hal.h"
#include "../include/common/types.h"

using namespace openexo;
using namespace openexo::hal;

class MotorTest {
private:
    CANMotor* left_hip_motor;
    CANMotor* right_hip_motor;
    CANMotor* left_ankle_motor;
    CANMotor* right_ankle_motor;
    CAN_HAL* can_hal;
    
    bool motors_enabled;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point pattern_start_time;
    
    const int time_to_stay_on_ms = 60000;  // 60秒后自动关闭
    const int pattern_period_ms = 2000;    // 2秒周期的正弦波
    const float left_magnitude = 1.0f;     // 左侧扭矩幅值
    const float right_magnitude = 1.0f;    // 右侧扭矩幅值
    
public:
    MotorTest() : motors_enabled(false) {
        // 初始化GPIO和CAN
        GPIO_HAL::init();
        can_hal = new CAN_HAL();
        can_hal->init("can0", 1000000);  // 1Mbps CAN总线
        
        // 创建电机实例 (使用标准的CAN ID)
        left_hip_motor = new CANMotor(1, can_hal);    // CAN ID 1
        right_hip_motor = new CANMotor(2, can_hal);   // CAN ID 2
        left_ankle_motor = new CANMotor(3, can_hal);  // CAN ID 3
        right_ankle_motor = new CANMotor(4, can_hal); // CAN ID 4
        
        start_time = std::chrono::steady_clock::now();
        pattern_start_time = start_time;
        
        std::cout << "电机测试程序启动" << std::endl;
        std::cout << "Left_hip_angle,Right_hip_angle,Left_hip_setpoint,Right_hip_setpoint" << std::endl;
        
        // 初始化电机
        initializeMotors();
    }
    
    ~MotorTest() {
        // 关闭所有电机
        disableAllMotors();
        
        delete left_hip_motor;
        delete right_hip_motor;
        delete left_ankle_motor;
        delete right_ankle_motor;
        delete can_hal;
        
        // GPIO_HAL::cleanup(); // 不需要显式清理
    }
    
    void initializeMotors() {
        std::cout << "正在初始化电机..." << std::endl;
        
        // 使能所有电机（使用实际可用的方法）
        left_hip_motor->setEnabled(true);
        right_hip_motor->setEnabled(true);
        left_ankle_motor->setEnabled(true);
        right_ankle_motor->setEnabled(true);
        
        // 等待电机启动
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // 重置电机（使用实际可用的方法）
        std::cout << "重置电机..." << std::endl;
        left_hip_motor->reset();
        right_hip_motor->reset();
        left_ankle_motor->reset();
        right_ankle_motor->reset();
        
        motors_enabled = true;
        std::cout << "电机初始化完成" << std::endl;
    }
    
    void disableAllMotors() {
        if (motors_enabled) {
            std::cout << "正在关闭电机..." << std::endl;
            left_hip_motor->setEnabled(false);
            right_hip_motor->setEnabled(false);
            left_ankle_motor->setEnabled(false);
            right_ankle_motor->setEnabled(false);
            motors_enabled = false;
            std::cout << "电机已关闭" << std::endl;
        }
    }
    
    void run() {
        auto last_time = std::chrono::steady_clock::now();
        const int state_period_ms = 1;
        
        while (true) {
            auto current_time = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - last_time).count();
            
            if (elapsed >= state_period_ms) {
                // 检查是否需要关闭电机
                auto total_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                    current_time - start_time).count();
                
                if (motors_enabled && total_elapsed > time_to_stay_on_ms) {
                    disableAllMotors();
                    break;
                }
                
                if (motors_enabled) {
                    // 计算正弦波扭矩命令
                    auto pattern_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                        current_time - pattern_start_time).count();
                    
                    float angle_deg = 360.0f * pattern_elapsed / pattern_period_ms;
                    float left_torque_command = left_magnitude * std::sin(angle_deg * M_PI / 180.0f);
                    float right_torque_command = right_magnitude * std::sin(angle_deg * M_PI / 180.0f);
                    
                    // 发送扭矩命令（使用实际可用的方法）
                    left_hip_motor->setTargetTorque(left_torque_command);
                    right_hip_motor->setTargetTorque(right_torque_command);
                    left_ankle_motor->setTargetTorque(left_torque_command);
                    right_ankle_motor->setTargetTorque(right_torque_command);
                    
                    // 更新电机状态
                    left_hip_motor->update();
                    right_hip_motor->update();
                    left_ankle_motor->update();
                    right_ankle_motor->update();
                    
                    // 获取电机状态（使用实际可用的方法）
                    MotorStatus left_hip_status = left_hip_motor->getState();
                    MotorStatus right_hip_status = right_hip_motor->getState();
                    
                    // 输出数据
                    std::cout << std::fixed << std::setprecision(3)
                             << left_hip_status.position << ","
                             << right_hip_status.position << ","
                             << left_torque_command << ","
                             << right_torque_command << std::endl;
                }
                
                last_time = current_time;
            }
            
            // 短暂休眠避免CPU占用过高
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    }
};

int main(int argc, char* argv[]) {
    std::cout << "CAN电机测试程序" << std::endl;
    std::cout << "注意：请确保CAN总线已正确配置并连接电机" << std::endl;
    std::cout << "程序将运行60秒后自动停止" << std::endl;
    
    try {
        MotorTest test;
        test.run();
    } catch (const std::exception& e) {
        std::cerr << "电机测试错误: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "电机测试完成" << std::endl;
    return 0;
}
