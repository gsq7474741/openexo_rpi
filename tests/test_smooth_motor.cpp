/**
 * @file test_smooth_motor.cpp
 * @brief 集成平滑控制算法的电机测试程序
 * 
 * 基于标定结果，集成了滤波、平滑、死区处理等算法
 * 解决电机反馈跳变问题
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <cmath>
#include <iomanip>
#include <algorithm>
#include "../include/motor/new_can_motor.h"
#include "../include/hal/can_hal.h"

using namespace openexo;
using namespace openexo::hal;

class SmoothMotorTest {
private:
    NewCANMotor* motor1;
    CAN_HAL* can_hal;
    
    // 测试参数
    int test_duration_ms = 30000;  // 30秒
    int control_frequency_hz = 50; // 50Hz控制频率
    int display_frequency_hz = 10; // 10Hz显示频率
    int control_period_ms;
    int display_period_ms;
    
    // 平滑控制参数
    float current_filter_alpha = 0.3f;  // 电流滤波系数
    float velocity_filter_alpha = 0.2f; // 速度滤波系数
    float max_current_step = 0.02f;     // 最大电流步长(A)
    float current_deadband = 0.01f;     // 电流死区(A)
    float target_smooth_rate = 0.1f;    // 目标值平滑速率
    
    // 滤波后的值
    float filtered_current = 0.0f;
    float filtered_velocity = 0.0f;
    float filtered_position = 0.0f;
    
    // 控制变量
    float current_target_velocity = 0.0f;
    float current_target_current = 0.0f;
    float current_target_position = 0.0f;
    
    // 平滑目标值
    float smooth_target_current = 0.0f;
    float smooth_target_velocity = 0.0f;
    
    // 时间控制
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point pattern_start_time;
    std::chrono::steady_clock::time_point last_control_time;
    std::chrono::steady_clock::time_point last_display_time;
    
    // 测试状态
    int test_phase = 0;
    bool single_mode = false;
    
public:
    SmoothMotorTest(int control_freq = 50, int display_freq = 10, int duration_s = 30) 
        : control_frequency_hz(control_freq), display_frequency_hz(display_freq), 
          test_duration_ms(duration_s * 1000) {
        
        control_period_ms = 1000 / control_frequency_hz;
        display_period_ms = 1000 / display_frequency_hz;
        
        can_hal = new CAN_HAL();
        motor1 = nullptr;
    }
    
    ~SmoothMotorTest() {
        cleanup();
    }
    
    bool initialize() {
        std::cout << "=== 平滑电机控制测试 ===" << std::endl;
        std::cout << "控制频率: " << control_frequency_hz << "Hz (" << control_period_ms << "ms)" << std::endl;
        std::cout << "显示频率: " << display_frequency_hz << "Hz (" << display_period_ms << "ms)" << std::endl;
        std::cout << "测试时长: " << test_duration_ms / 1000 << "秒" << std::endl;
        std::cout << "平滑参数 - 电流滤波: " << current_filter_alpha 
                  << ", 速度滤波: " << velocity_filter_alpha << std::endl;
        std::cout << "控制参数 - 最大步长: " << max_current_step 
                  << "A, 死区: " << current_deadband << "A" << std::endl;
        std::cout << std::endl;
        
        // 初始化CAN接口
        if (!can_hal->init("can0", 500000)) {
            std::cerr << "CAN接口初始化失败！" << std::endl;
            return false;
        }
        
        // 创建电机对象
        motor1 = new NewCANMotor(1, can_hal);
        
        // 初始化电机
        if (!motor1->init()) {
            std::cerr << "电机1初始化失败！" << std::endl;
            return false;
        }
        
        // 设置电机参数
        motor1->setFeedbackMode(FeedbackMode::ACTIVE_10MS);
        motor1->setEnabled(true);
        
        // 初始化滤波值
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        updateSmoothControl();
        filtered_current = motor1->getCurrentCurrent();
        filtered_velocity = motor1->getCurrentVelocity();
        filtered_position = motor1->getCurrentPosition();
        
        std::cout << "电机初始化完成" << std::endl;
        return true;
    }
    
    /**
     * @brief 平滑控制更新
     */
    void updateSmoothControl() {
        // 更新电机反馈
        motor1->update();
        
        // 滤波处理
        float raw_current = motor1->getCurrentCurrent();
        float raw_velocity = motor1->getCurrentVelocity();
        float raw_position = motor1->getCurrentPosition();
        
        // 检查异常值（如-5.179A）
        if (std::abs(raw_current) > 3.0f) {
            std::cout << "警告：检测到异常电流值 " << raw_current << "A，可能是传感器故障" << std::endl;
            raw_current = filtered_current; // 使用上一次的滤波值
        }
        
        filtered_current = current_filter_alpha * raw_current + 
                          (1.0f - current_filter_alpha) * filtered_current;
        filtered_velocity = velocity_filter_alpha * raw_velocity + 
                           (1.0f - velocity_filter_alpha) * filtered_velocity;
        filtered_position = 0.1f * raw_position + 0.9f * filtered_position; // 位置滤波
        
        // 目标值平滑处理
        smoothTargets();
    }
    
    /**
     * @brief 目标值平滑处理
     */
    void smoothTargets() {
        // 电流目标平滑
        float current_diff = current_target_current - smooth_target_current;
        if (std::abs(current_diff) > max_current_step) {
            smooth_target_current += (current_diff > 0 ? max_current_step : -max_current_step);
        } else {
            smooth_target_current += current_diff * target_smooth_rate;
        }
        
        // 死区处理
        float control_current = smooth_target_current;
        if (std::abs(control_current) < current_deadband) {
            control_current = 0.0f;
        }
        
        // 速度目标平滑（类似处理）
        float velocity_diff = current_target_velocity - smooth_target_velocity;
        float max_velocity_step = 20.0f; // 最大速度步长 RPM
        if (std::abs(velocity_diff) > max_velocity_step) {
            smooth_target_velocity += (velocity_diff > 0 ? max_velocity_step : -max_velocity_step);
        } else {
            smooth_target_velocity += velocity_diff * target_smooth_rate;
        }
    }
    
    void runTest(int test_mode = -1) {
        if (test_mode >= 0) {
            single_mode = true;
            test_phase = test_mode;
            switchTestMode(test_phase);
        }
        
        printTableHeader();
        
        start_time = std::chrono::steady_clock::now();
        pattern_start_time = start_time;
        last_display_time = start_time;
        last_control_time = start_time;
        
        while (true) {
            auto current_time = std::chrono::steady_clock::now();
            auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - start_time).count();
            
            if (elapsed_ms >= test_duration_ms) break;
            
            // 自动切换模式（如果不是单一模式）
            if (!single_mode) {
                int new_phase = static_cast<int>(elapsed_ms / 10000) % 3;
                if (new_phase != test_phase) {
                    test_phase = new_phase;
                    switchTestMode(test_phase);
                    pattern_start_time = current_time;
                }
            }
            
            // 控制指令发送
            auto control_elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - last_control_time).count();
            if (control_elapsed_ms >= control_period_ms) {
                auto pattern_elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    current_time - pattern_start_time).count();
                generateControlSignals(test_phase, pattern_elapsed_ms);
                last_control_time = current_time;
            }
            
            // 更新平滑控制
            updateSmoothControl();
            
            // 显示状态
            auto display_elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - last_display_time).count();
            if (display_elapsed_ms >= display_period_ms) {
                printStatus(elapsed_ms / 1000.0f, test_phase);
                last_display_time = current_time;
            }
            
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        
        std::cout << "\n=== 测试完成 ===" << std::endl;
        std::cout << "平滑控制效果评估：" << std::endl;
        std::cout << "1. 观察滤波值是否比原始值更平滑" << std::endl;
        std::cout << "2. 目标值变化时是否减少了跳变" << std::endl;
        std::cout << "3. 异常值是否被正确过滤" << std::endl;
    }
    
    void switchTestMode(int mode) {
        const char* mode_names[] = {"速度环", "电流环", "位置环"};
        std::cout << "\n=== 切换到" << mode_names[mode] << "测试 ===" << std::endl;
        
        switch (mode) {
            case 0: // 速度环
                motor1->setMode(NewMotorMode::VELOCITY_LOOP);
                break;
            case 1: // 电流环
                motor1->setMode(NewMotorMode::CURRENT_LOOP);
                break;
            case 2: // 位置环
                motor1->setMode(NewMotorMode::POSITION_LOOP);
                break;
        }
    }
    
    void generateControlSignals(int mode, long pattern_elapsed_ms) {
        float t = pattern_elapsed_ms / 1000.0f;
        float sin_wave = std::sin(2.0f * M_PI * 0.1f * t); // 0.1Hz正弦波
        
        switch (mode) {
            case 0: // 速度环测试
            {
                float velocity_amplitude = 100.0f; // RPM
                current_target_velocity = velocity_amplitude * sin_wave;
                motor1->setTargetVelocity(smooth_target_velocity); // 使用平滑值
                break;
            }
            
            case 1: // 电流环测试
            {
                float current_amplitude = 0.3f; // A
                current_target_current = current_amplitude * sin_wave;
                motor1->setTargetCurrent(smooth_target_current); // 使用平滑值
                break;
            }
            
            case 2: // 位置环测试
            {
                float position_range = 180.0f; // 度
                current_target_position = position_range * (0.5f + 0.5f * sin_wave);
                motor1->setTargetPosition(current_target_position);
                break;
            }
        }
    }
    
    void printTableHeader() {
        std::cout << std::endl;
        std::cout << "+--------+--------+----------+----------+----------+----------+----------+----------+----------+" << std::endl;
        std::cout << "| 时间(s) | 模式   | 目标值   | 平滑值   | 原始反馈 | 滤波反馈 | 原始速度 | 滤波速度 | 滤波位置 |" << std::endl;
        std::cout << "+--------+--------+----------+----------+----------+----------+----------+----------+----------+" << std::endl;
    }
    
    void printStatus(float time_s, int phase) {
        const char* mode_names[] = {"速度环", "电流环", "位置环"};
        
        // 根据模式显示不同的目标值和平滑值
        float target_value, smooth_value;
        std::string unit;
        
        switch (phase) {
            case 0: // 速度环
                target_value = current_target_velocity;
                smooth_value = smooth_target_velocity;
                unit = "RPM";
                break;
            case 1: // 电流环
                target_value = current_target_current;
                smooth_value = smooth_target_current;
                unit = "A";
                break;
            case 2: // 位置环
                target_value = current_target_position;
                smooth_value = current_target_position; // 位置不需要平滑
                unit = "°";
                break;
        }
        
        std::cout << "| " << std::fixed << std::setprecision(2) << std::setw(6) << time_s << " | "
                  << std::setw(6) << mode_names[phase] << " | "
                  << std::setprecision(2) << std::setw(8) << target_value << unit << " | "
                  << std::setw(8) << smooth_value << unit << " | "
                  << std::setprecision(3) << std::setw(8) << motor1->getCurrentCurrent() << "A | "
                  << std::setw(8) << filtered_current << "A | "
                  << std::setprecision(1) << std::setw(8) << motor1->getCurrentVelocity() << "RPM | "
                  << std::setw(8) << filtered_velocity << "RPM | "
                  << std::setprecision(1) << std::setw(8) << filtered_position << "° |" << std::endl;
    }
    
    void cleanup() {
        if (motor1) {
            motor1->setEnabled(false);
            delete motor1;
            motor1 = nullptr;
        }
        
        if (can_hal) {
            can_hal->close();
            delete can_hal;
            can_hal = nullptr;
        }
    }
};

void printUsage(const char* program_name) {
    std::cout << "用法: " << program_name << " [模式] [控制频率] [显示频率] [时长]" << std::endl;
    std::cout << "模式: 0=速度环, 1=电流环, 2=位置环, -1=自动切换（默认）" << std::endl;
    std::cout << "控制频率: Hz，默认50" << std::endl;
    std::cout << "显示频率: Hz，默认10" << std::endl;
    std::cout << "时长: 秒，默认30" << std::endl;
    std::cout << "示例:" << std::endl;
    std::cout << "  " << program_name << " 1 50 10 30    # 电流环，50Hz控制，10Hz显示，30秒" << std::endl;
    std::cout << "  " << program_name << " -1 100 20 60  # 自动切换，100Hz控制，20Hz显示，60秒" << std::endl;
}

int main(int argc, char* argv[]) {
    int test_mode = -1;  // 默认自动切换
    int control_freq = 50;
    int display_freq = 10;
    int duration_s = 30;
    
    // 解析命令行参数
    if (argc > 1) {
        if (std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help") {
            printUsage(argv[0]);
            return 0;
        }
        test_mode = std::atoi(argv[1]);
    }
    
    if (argc > 2) control_freq = std::atoi(argv[2]);
    if (argc > 3) display_freq = std::atoi(argv[3]);
    if (argc > 4) duration_s = std::atoi(argv[4]);
    
    std::cout << "平滑电机控制测试程序" << std::endl;
    std::cout << "集成滤波、平滑、死区处理算法" << std::endl;
    std::cout << "解决电机反馈跳变问题" << std::endl;
    std::cout << std::endl;
    
    SmoothMotorTest test(control_freq, display_freq, duration_s);
    
    if (!test.initialize()) {
        std::cerr << "测试程序初始化失败！" << std::endl;
        return -1;
    }
    
    try {
        test.runTest(test_mode);
    } catch (const std::exception& e) {
        std::cerr << "测试过程中发生异常: " << e.what() << std::endl;
        return -1;
    }
    
    return 0;
}
