/**
 * @file current_control_fix.cpp
 * @brief 电流控制跳变修复程序
 * 
 * 基于标定结果，实现平滑的电流控制，消除跳变现象
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <thread>
#include <cmath>
#include <iomanip>
#include <algorithm>
#include "../include/motor/new_can_motor.h"
#include "../include/hal/can_hal.h"

using namespace openexo;
using namespace openexo::hal;

class SmoothCurrentController {
private:
    NewCANMotor* motor;
    CAN_HAL* can_hal;
    int motor_id;
    
    // 滤波参数
    float current_filter_alpha = 0.3f;  // 电流滤波系数
    float velocity_filter_alpha = 0.2f; // 速度滤波系数
    
    // 滤波后的值
    float filtered_current = 0.0f;
    float filtered_velocity = 0.0f;
    
    // 控制参数
    float max_current_step = 0.02f;     // 最大电流步长(A)
    float current_deadband = 0.01f;     // 电流死区(A)
    
    // 目标值平滑
    float target_current = 0.0f;
    float smooth_target = 0.0f;
    float target_smooth_rate = 0.1f;    // 目标值平滑速率
    
public:
    SmoothCurrentController(int motor_id = 1) : motor_id(motor_id) {
        can_hal = new CAN_HAL();
        motor = nullptr;
    }
    
    ~SmoothCurrentController() {
        cleanup();
    }
    
    bool initialize() {
        std::cout << "=== 平滑电流控制器 ===" << std::endl;
        std::cout << "电机ID: " << motor_id << std::endl;
        std::cout << "目标: 消除电流控制跳变" << std::endl;
        std::cout << std::endl;
        
        // 初始化CAN接口
        if (!can_hal->init("can0", 500000)) {
            std::cerr << "CAN接口初始化失败！" << std::endl;
            return false;
        }
        
        // 创建电机对象
        motor = new NewCANMotor(motor_id, can_hal);
        
        // 初始化电机
        if (!motor->init()) {
            std::cerr << "电机初始化失败！" << std::endl;
            return false;
        }
        
        // 设置电流环模式
        motor->setMode(NewMotorMode::CURRENT_LOOP);
        motor->setFeedbackMode(FeedbackMode::ACTIVE_10MS);
        motor->setEnabled(true);
        
        // 初始化滤波值
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        motor->update();
        filtered_current = motor->getCurrentCurrent();
        filtered_velocity = motor->getCurrentVelocity();
        
        std::cout << "平滑控制器初始化完成" << std::endl;
        std::cout << "滤波参数 - 电流: " << current_filter_alpha 
                  << ", 速度: " << velocity_filter_alpha << std::endl;
        std::cout << "控制参数 - 最大步长: " << max_current_step 
                  << "A, 死区: " << current_deadband << "A" << std::endl;
        std::cout << std::endl;
        
        return true;
    }
    
    /**
     * @brief 设置目标电流（带平滑处理）
     */
    void setTargetCurrent(float target) {
        target_current = target;
    }
    
    /**
     * @brief 更新控制器（包含滤波和平滑控制）
     */
    void update() {
        // 更新电机反馈
        motor->update();
        
        // 滤波处理
        float raw_current = motor->getCurrentCurrent();
        float raw_velocity = motor->getCurrentVelocity();
        
        filtered_current = current_filter_alpha * raw_current + 
                          (1.0f - current_filter_alpha) * filtered_current;
        filtered_velocity = velocity_filter_alpha * raw_velocity + 
                           (1.0f - velocity_filter_alpha) * filtered_velocity;
        
        // 目标值平滑
        float target_diff = target_current - smooth_target;
        if (std::abs(target_diff) > max_current_step) {
            smooth_target += (target_diff > 0 ? max_current_step : -max_current_step);
        } else {
            smooth_target += target_diff * target_smooth_rate;
        }
        
        // 死区处理
        float control_current = smooth_target;
        if (std::abs(control_current) < current_deadband) {
            control_current = 0.0f;
        }
        
        // 发送平滑后的控制指令
        motor->setTargetCurrent(control_current);
    }
    
    /**
     * @brief 获取滤波后的电流
     */
    float getFilteredCurrent() const { return filtered_current; }
    
    /**
     * @brief 获取滤波后的速度
     */
    float getFilteredVelocity() const { return filtered_velocity; }
    
    /**
     * @brief 获取原始电流
     */
    float getRawCurrent() const { return motor->getCurrentCurrent(); }
    
    /**
     * @brief 获取原始速度
     */
    float getRawVelocity() const { return motor->getCurrentVelocity(); }
    
    /**
     * @brief 获取当前位置
     */
    float getCurrentPosition() const { return motor->getCurrentPosition(); }
    
    /**
     * @brief 获取平滑目标值
     */
    float getSmoothTarget() const { return smooth_target; }
    
    /**
     * @brief 运行对比测试
     */
    void runComparisonTest() {
        std::cout << "=== 跳变修复对比测试 ===" << std::endl;
        std::cout << "测试序列: 0A → 0.3A → 0A → -0.3A → 0A" << std::endl;
        std::cout << "每个阶段持续3秒，观察跳变改善效果" << std::endl;
        std::cout << std::endl;
        
        printTableHeader();
        
        // 测试序列
        float test_currents[] = {0.0f, 0.3f, 0.0f, -0.3f, 0.0f};
        int num_phases = sizeof(test_currents) / sizeof(test_currents[0]);
        
        auto start_time = std::chrono::steady_clock::now();
        
        for (int phase = 0; phase < num_phases; phase++) {
            setTargetCurrent(test_currents[phase]);
            auto phase_start = std::chrono::steady_clock::now();
            
            std::cout << "\n--- 阶段 " << (phase + 1) << ": 目标电流 " 
                      << test_currents[phase] << "A ---" << std::endl;
            
            // 每个阶段运行3秒
            while (true) {
                auto current_time = std::chrono::steady_clock::now();
                auto phase_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                    current_time - phase_start).count();
                
                if (phase_elapsed >= 3000) break; // 3秒
                
                update();
                
                // 每100ms输出一次状态
                if (phase_elapsed % 100 == 0) {
                    auto total_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                        current_time - start_time).count();
                    
                    printStatus(total_elapsed / 1000.0f, test_currents[phase]);
                }
                
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }
        
        std::cout << "\n=== 测试完成 ===" << std::endl;
        std::cout << "观察结果：" << std::endl;
        std::cout << "1. 目标值变化时是否还有跳变？" << std::endl;
        std::cout << "2. 滤波后的值是否更平滑？" << std::endl;
        std::cout << "3. 零电流时是否稳定？" << std::endl;
    }
    
    /**
     * @brief 参数调优测试
     */
    void runParameterTuning() {
        std::cout << "\n=== 参数调优测试 ===" << std::endl;
        
        // 测试不同的滤波参数
        float alpha_values[] = {0.1f, 0.3f, 0.5f, 0.7f};
        
        for (float alpha : alpha_values) {
            current_filter_alpha = alpha;
            velocity_filter_alpha = alpha * 0.7f;
            
            std::cout << "\n--- 测试滤波系数: " << alpha << " ---" << std::endl;
            
            // 简单的阶跃测试
            setTargetCurrent(0.2f);
            
            for (int i = 0; i < 50; i++) { // 0.5秒测试
                update();
                
                if (i % 10 == 0) {
                    std::cout << "时间: " << (i * 10) << "ms, "
                              << "原始电流: " << std::fixed << std::setprecision(3) << getRawCurrent() << "A, "
                              << "滤波电流: " << getFilteredCurrent() << "A, "
                              << "原始速度: " << std::setprecision(1) << getRawVelocity() << "RPM, "
                              << "滤波速度: " << getFilteredVelocity() << "RPM" << std::endl;
                }
                
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            
            setTargetCurrent(0.0f);
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        
        // 恢复默认参数
        current_filter_alpha = 0.3f;
        velocity_filter_alpha = 0.2f;
    }
    
    void cleanup() {
        if (motor) {
            motor->setEnabled(false);
            delete motor;
            motor = nullptr;
        }
        
        if (can_hal) {
            can_hal->close();
            delete can_hal;
            can_hal = nullptr;
        }
    }

private:
    void printTableHeader() {
        std::cout << "+--------+----------+----------+----------+----------+----------+----------+" << std::endl;
        std::cout << "| 时间(s) | 目标(A)  | 平滑(A)  | 原始(A)  | 滤波(A)  | 原始速度 | 滤波速度 |" << std::endl;
        std::cout << "+--------+----------+----------+----------+----------+----------+----------+" << std::endl;
    }
    
    void printStatus(float time_s, float target) {
        std::cout << "| " << std::fixed << std::setprecision(2) << std::setw(6) << time_s << " | "
                  << std::setprecision(3) << std::setw(8) << target << " | "
                  << std::setw(8) << getSmoothTarget() << " | "
                  << std::setw(8) << getRawCurrent() << " | "
                  << std::setw(8) << getFilteredCurrent() << " | "
                  << std::setprecision(1) << std::setw(8) << getRawVelocity() << " | "
                  << std::setw(8) << getFilteredVelocity() << " |" << std::endl;
    }
};

void printUsage(const char* program_name) {
    std::cout << "用法: " << program_name << " [电机ID] [测试类型]" << std::endl;
    std::cout << "电机ID: 1-8，默认为1" << std::endl;
    std::cout << "测试类型:" << std::endl;
    std::cout << "  compare - 跳变修复对比测试（默认）" << std::endl;
    std::cout << "  tune    - 参数调优测试" << std::endl;
    std::cout << "示例:" << std::endl;
    std::cout << "  " << program_name << " 1 compare  # 对比测试" << std::endl;
    std::cout << "  " << program_name << " 1 tune     # 参数调优" << std::endl;
}

int main(int argc, char* argv[]) {
    int motor_id = 1;
    std::string test_type = "compare";
    
    // 解析命令行参数
    if (argc > 1) {
        if (std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help") {
            printUsage(argv[0]);
            return 0;
        }
        motor_id = std::atoi(argv[1]);
        if (motor_id < 1 || motor_id > 8) {
            std::cerr << "错误：无效的电机ID " << motor_id << std::endl;
            return -1;
        }
    }
    
    if (argc > 2) {
        test_type = argv[2];
    }
    
    std::cout << "电流控制跳变修复程序" << std::endl;
    std::cout << "基于标定结果的优化控制算法" << std::endl;
    std::cout << "电机ID: " << motor_id << std::endl;
    std::cout << "测试类型: " << test_type << std::endl;
    std::cout << std::endl;
    
    SmoothCurrentController controller(motor_id);
    
    if (!controller.initialize()) {
        std::cerr << "控制器初始化失败！" << std::endl;
        return -1;
    }
    
    try {
        if (test_type == "compare") {
            controller.runComparisonTest();
        } else if (test_type == "tune") {
            controller.runParameterTuning();
        } else {
            std::cerr << "未知的测试类型: " << test_type << std::endl;
            printUsage(argv[0]);
            return -1;
        }
        
        std::cout << "\n=== 修复方案总结 ===" << std::endl;
        std::cout << "1. 目标值平滑：避免突然的电流跳跃" << std::endl;
        std::cout << "2. 反馈滤波：减少传感器噪声影响" << std::endl;
        std::cout << "3. 死区处理：避免小电流时的抖动" << std::endl;
        std::cout << "4. 步长限制：控制电流变化速率" << std::endl;
        std::cout << "\n建议将这些算法集成到主控制程序中！" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "测试过程中发生异常: " << e.what() << std::endl;
        return -1;
    }
    
    return 0;
}
