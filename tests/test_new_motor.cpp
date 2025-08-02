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
    // 按照初始化列表的顺序声明成员变量
    int test_duration_ms;                   // 可配置的测试时间
    bool motor_enabled;
    float current_target_velocity;
    float current_target_current;
    float current_target_position;
    
    // 平滑控制参数
    float current_filter_alpha;             // 电流滤波系数
    float velocity_filter_alpha;            // 速度滤波系数
    float position_filter_alpha;            // 位置滤波系数
    float max_current_step;                 // 最大电流步长(A)
    float max_velocity_step;                // 最大速度步长(RPM)
    float current_deadband;                 // 电流死区(A)
    float target_smooth_rate;               // 目标值平滑速率
    
    // 滤波后的值
    float filtered_current;
    float filtered_velocity;
    float filtered_position;
    
    // 平滑目标值
    float smooth_target_current;
    float smooth_target_velocity;
    float smooth_target_position;
    
    // CAN相关对象
    NewCANMotor* motor1;
    CAN_HAL* can_hal;
    
    // 时间相关
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point pattern_start_time;
    const int pattern_period_ms = 20000;    // 5秒周期
    const float velocity_amplitude = 5.0f; // 速度幅值 ±50RPM
    const float current_amplitude = 0.5f;   // 电流幅值 ±0.5A
    const float position_range = 180.0f;    // 位置范围 0~180°
    
    // 频率控制参数
    int control_frequency_hz;               // 控制指令频率 (Hz)
    int control_period_ms;                  // 控制周期 (ms)
    int display_frequency_hz;               // 显示频率 (Hz)
    int display_period_ms;                  // 显示周期 (ms)
    std::chrono::steady_clock::time_point last_display_time;  // 上次显示时间
    std::chrono::steady_clock::time_point last_control_time;  // 上次控制指令时间
    
public:
    NewMotorTest(int duration_ms = 30000, int control_freq_hz = 10, int display_freq_hz = 50) 
        : test_duration_ms(duration_ms), motor_enabled(false), 
          current_target_velocity(0.0f), current_target_current(0.0f), current_target_position(0.0f),
          // 初始化平滑控制参数（优化后的参数）
          current_filter_alpha(0.85f), velocity_filter_alpha(0.1f), position_filter_alpha(0.1f),
          max_current_step(0.05f), max_velocity_step(30.0f), current_deadband(0.05f), target_smooth_rate(0.05f),
          // 初始化滤波值
          filtered_current(0.0f), filtered_velocity(0.0f), filtered_position(0.0f),
          // 初始化平滑目标值
          smooth_target_current(0.0f), smooth_target_velocity(0.0f), smooth_target_position(0.0f),
          control_frequency_hz(control_freq_hz), control_period_ms(1000 / control_freq_hz),
          display_frequency_hz(display_freq_hz), display_period_ms(1000 / display_freq_hz) {
        // 初始化CAN接口
        can_hal = new CAN_HAL();
        
        // 创建电机实例
        motor1 = new NewCANMotor(1, can_hal);
    }
    
    ~NewMotorTest() {
        cleanup();
        // cleanup()已经删除了所有对象，不需要重复删除
    }
    
    bool initialize() {
        std::cout << "=== 新型CAN电机测试程序 ===" << std::endl;
        std::cout << "基于官方motor_doc.md协议规范" << std::endl;
        std::cout << "测试电机ID: " << 1 << std::endl;
        std::cout << "测试时长: " << test_duration_ms / 1000 << "秒" << std::endl;
        std::cout << "协议版本: 官方M15系列电机协议" << std::endl;
        std::cout << "反馈标识符: 0x97 (电机1)" << std::endl;
        std::cout << "控制指令频率: " << control_frequency_hz << " Hz (周期: " << control_period_ms << "ms)" << std::endl;
        std::cout << "显示反馈频率: " << display_frequency_hz << " Hz (周期: " << display_period_ms << "ms)" << std::endl;
        std::cout << "电机反馈频率: " << motor1->getFeedbackRate() << " Hz (硬件固定)" << std::endl;
        std::cout << "查询间隔: 每" << motor1->getQueryInterval() << "次update调用查询一次" << std::endl;
        std::cout << std::endl;
        
        // 初始化CAN接口
        if (!can_hal->init("can0", 500000)) {  // 500kbps
            std::cerr << "CAN接口初始化失败！" << std::endl;
            return false;
        }
        
        // 初始化电机
        std::cout << "正在初始化电机..." << std::endl;
        if (!motor1->init()) {
            std::cerr << "电机初始化失败！" << std::endl;
            return false;
        }
        
        std::cout << "电机初始化完成" << std::endl;
        
        // 设置默认反馈方式为10ms主动上报
        std::cout << "设置反馈方式..." << std::endl;
        motor1->setFeedbackMode(FeedbackMode::ACTIVE_10MS);
        
        // 立即使能电机并设置初始模式
        std::cout << "正在使能电机..." << std::endl;
        motor1->setEnabled(true);
        motor_enabled = true;
        
        std::cout << "电机使能完成" << std::endl;
        
        // 等待一段时间让设置生效
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        
        // 初始化滤波值
        initializeSmoothControl();
        
        return true;
    }
    
    /**
     * @brief 初始化平滑控制
     */
    void initializeSmoothControl() {
        std::cout << "初始化平滑控制算法..." << std::endl;
        std::cout << "滤波参数 - 电流: " << current_filter_alpha 
                  << ", 速度: " << velocity_filter_alpha 
                  << ", 位置: " << position_filter_alpha << std::endl;
        std::cout << "控制参数 - 最大电流步长: " << max_current_step 
                  << "A, 最大速度步长: " << max_velocity_step 
                  << "RPM, 死区: " << current_deadband << "A" << std::endl;
        
        // 获取初始反馈值作为滤波初值
        for (int i = 0; i < 10; i++) {
            motor1->update();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        
        filtered_current = motor1->getCurrentCurrent();
        filtered_velocity = motor1->getCurrentVelocity();
        filtered_position = motor1->getCurrentPosition();
        
        smooth_target_current = 0.0f;
        smooth_target_velocity = 0.0f;
        smooth_target_position = filtered_position;
        
        std::cout << "平滑控制初始化完成" << std::endl;
        std::cout << "初始滤波值 - 电流: " << filtered_current 
                  << "A, 速度: " << filtered_velocity 
                  << "RPM, 位置: " << filtered_position << "°" << std::endl;
        std::cout << std::endl;
    }
    
    /**
     * @brief 更新平滑控制（滤波和目标值平滑）
     */
    void updateSmoothControl() {
        // 更新电机反馈
        motor1->update();
        
        // 获取原始反馈值
        float raw_current = motor1->getCurrentCurrent();
        float raw_velocity = motor1->getCurrentVelocity();
        float raw_position = motor1->getCurrentPosition();
        
        // 增强异常值检测和处理
        // 电流异常值检测：超过合理范围或与上次值差异过大
        if (std::abs(raw_current) > 2.0f || std::abs(raw_current - filtered_current) > 1.0f) {
            // 检测到异常电流值，使用上一次的滤波值
            raw_current = filtered_current;
        }
        
        // 速度异常值检测：超过合理范围或变化过大
        if (std::abs(raw_velocity) > 500.0f || std::abs(raw_velocity - filtered_velocity) > 200.0f) {
            // 检测到异常速度值，使用上一次的滤波值
            raw_velocity = filtered_velocity;
        }
        
        // 滤波处理
        filtered_current = current_filter_alpha * raw_current + 
                          (1.0f - current_filter_alpha) * filtered_current;
        filtered_velocity = velocity_filter_alpha * raw_velocity + 
                           (1.0f - velocity_filter_alpha) * filtered_velocity;
        filtered_position = position_filter_alpha * raw_position + 
                           (1.0f - position_filter_alpha) * filtered_position;
        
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
        
        // 速度目标平滑
        float velocity_diff = current_target_velocity - smooth_target_velocity;
        if (std::abs(velocity_diff) > max_velocity_step) {
            smooth_target_velocity += (velocity_diff > 0 ? max_velocity_step : -max_velocity_step);
        } else {
            smooth_target_velocity += velocity_diff * target_smooth_rate;
        }
        
        // 位置目标平滑（位置通常不需要太强的平滑）
        float position_diff = current_target_position - smooth_target_position;
        smooth_target_position += position_diff * (target_smooth_rate * 2.0f);
    }
    
    void runTest(int test_mode = 3) {
        start_time = std::chrono::steady_clock::now();
        pattern_start_time = start_time;
        last_display_time = start_time;
        last_control_time = start_time;
        
        std::cout << "\n=== 开始电机测试 ===" << std::endl;
        printTableHeader();
        
        int test_phase = 0;  // 0:速度环, 1:电流环, 2:位置环
        bool single_mode = (test_mode != 3);  // 是否为单一模式测试
        
        // 如果是单一模式，立即设置对应模式
        if (single_mode) {
            test_phase = test_mode;
            switchTestMode(test_phase);
        }
        
        while (true) {
            auto current_time = std::chrono::steady_clock::now();
            auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - start_time).count();
            
            // 检查是否超时
            if (elapsed_ms >= test_duration_ms) {
                std::cout << "\n测试完成，程序退出" << std::endl;
                break;
            }
            
            // 自动切换模式（仅在test_mode=3时）
            if (!single_mode) {
                int new_phase = static_cast<int>(elapsed_ms / 10000) % 3;
                if (new_phase != test_phase) {
                    test_phase = new_phase;
                    switchTestMode(test_phase);
                    pattern_start_time = current_time;
                }
            }
            
            // 检查是否需要发送控制指令（基于控制频率）
            auto control_elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - last_control_time).count();
            
            if (control_elapsed_ms >= control_period_ms) {
                // 生成控制信号
                auto pattern_elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    current_time - pattern_start_time).count();
                
                generateControlSignals(test_phase, pattern_elapsed_ms);
                last_control_time = current_time;
            }
            
            // 更新平滑控制（包含电机状态更新和滤波处理）
            updateSmoothControl();
            
            // 检查是否需要显示状态信息（基于显示频率）
            auto display_elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - last_display_time).count();
            
            if (display_elapsed_ms >= display_period_ms) {
                printStatus(elapsed_ms / 1000.0f, test_phase);
                last_display_time = current_time;
            }
            
            // 控制循环频率（高频率用于接收反馈）
            std::this_thread::sleep_for(std::chrono::milliseconds(10));  // 100Hz循环用于接收反馈
        }
    }
    
private:
    void switchTestMode(int phase) {
        std::cout << "\n--- 切换测试模式 ---" << std::endl;
        
        switch (phase) {
            case 0:
                std::cout << "切换到速度环模式" << std::endl;
                motor1->setMode(NewMotorMode::VELOCITY_LOOP);
                motor1->setFeedbackMode(FeedbackMode::ACTIVE_10MS);
                break;
                
            case 1:
                std::cout << "切换到电流环模式" << std::endl;
                motor1->setMode(NewMotorMode::CURRENT_LOOP);
                break;
                
            case 2:
                std::cout << "切换到位置环模式" << std::endl;
                motor1->setMode(NewMotorMode::POSITION_LOOP);
                break;
        }
        
        // 启用电机
        motor1->setEnabled(true);
        motor_enabled = true;
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    void generateControlSignals(int phase, int pattern_elapsed_ms) {
        if (!motor_enabled) return;
        
        float time_factor = static_cast<float>(pattern_elapsed_ms) / pattern_period_ms;
        float sin_wave = std::sin(2.0f * M_PI * time_factor);
        
        switch (phase) {
            case 0: // 速度环测试
            {
                current_target_velocity = velocity_amplitude * sin_wave;
                // 注意：平滑处理在updateSmoothControl()中进行，这里发送平滑后的值
                motor1->setTargetVelocity(smooth_target_velocity);
                break;
            }
            
            case 1: // 电流环测试
            {
                current_target_current = current_amplitude * sin_wave;
                // 注意：平滑处理在updateSmoothControl()中进行，这里发送平滑后的值
                // 死区处理也在smoothTargets()中完成
                float control_current = smooth_target_current;
                if (std::abs(control_current) < current_deadband) {
                    control_current = 0.0f;
                }
                motor1->setTargetCurrent(control_current);
                break;
            }
            
            case 2: // 位置环测试
            {
                current_target_position = position_range * (0.5f + 0.5f * sin_wave);
                // 位置控制使用平滑后的目标值
                motor1->setTargetPosition(smooth_target_position);
                break;
            }
        }
    }
    
    void printTableHeader() {
        std::cout << std::endl;
        std::cout << "+--------+--------+----------+----------+----------+----------+----------+----------+------+------+" << std::endl;
        std::cout << "| 时间(s) | 模式   | 目标值   | 平滑值   | 原始反馈 | 滤波反馈 | 原始速度 | 滤波速度 | 状态 | 故障 |" << std::endl;
        std::cout << "+--------+--------+----------+----------+----------+----------+----------+----------+------+------+" << std::endl;
    }
    
    void printStatus(float time_s, int phase) {
        const char* mode_names[] = {"速度环", "电流环", "位置环"};
        
        // 获取电机状态
        auto state = motor1->getState();
        
        // 表格格式输出
        std::cout << "| " << std::fixed << std::setprecision(2) << std::setw(6) << time_s 
                  << " | " << std::setw(6) << mode_names[phase]
                  << " | ";
        
        // 目标值和平滑值
        switch (phase) {
            case 0: // 速度环
                std::cout << std::setw(8) << std::setprecision(1) << current_target_velocity << "RPM"
                          << " | " << std::setw(8) << std::setprecision(1) << smooth_target_velocity << "RPM";
                break;
                
            case 1: // 电流环
                std::cout << std::setw(8) << std::setprecision(2) << current_target_current << "A  "
                          << " | " << std::setw(8) << std::setprecision(2) << smooth_target_current << "A  ";
                break;
                
            case 2: // 位置环
                std::cout << std::setw(8) << std::setprecision(1) << current_target_position << "°  "
                          << " | " << std::setw(8) << std::setprecision(1) << smooth_target_position << "°  ";
                break;
        }
        
        // 原始反馈和滤波反馈对比
        std::cout << " | " << std::setw(8) << std::setprecision(2) << motor1->getCurrentCurrent() << "A"
                  << " | " << std::setw(8) << std::setprecision(2) << filtered_current << "A"
                  << " | " << std::setw(8) << std::setprecision(1) << motor1->getCurrentVelocity() << "RPM"
                  << " | " << std::setw(8) << std::setprecision(1) << filtered_velocity << "RPM"
                  << " | " << (state.is_enabled ? "启用" : "停止")
                  << " | 0x" << std::hex << std::setw(2) << std::setfill('0') << motor1->getFaultCode() << std::dec << std::setfill(' ')
                  << " |" << std::endl;
    }
    
    void printDetailedStatus() {
        std::cout << "\n--- 详细状态 ---" << std::endl;
        
        auto state = motor1->getState();
        
        std::cout << "电机: 模式=" << static_cast<int>(motor1->getCurrentMode())
                  << " 启用=" << (state.is_enabled ? "是" : "否")
                  << " 故障码=0x" << std::hex << motor1->getFaultCode() << std::dec
                  << " 温度=" << motor1->getTemperature() << "°C" << std::endl;
        
        // 显示当前反馈值范围检查
        float vel = motor1->getCurrentVelocity();
        float cur = motor1->getCurrentCurrent();
        float pos = motor1->getCurrentPosition();
        
        std::cout << "反馈数据: 速度=" << vel << "RPM (范围:±210)"
                  << " 电流=" << cur << "A (范围:±33)"
                  << " 位置=" << pos << "° (范围:0~360)" << std::endl;
        std::cout << std::endl;
    }
    
    void cleanup() {
        if (motor_enabled) {
            std::cout << "正在停止电机..." << std::endl;
            motor1->setEnabled(false);
            motor_enabled = false;
        }
        
        if (can_hal) {
            can_hal->close();
            delete can_hal;
        }
        
        if (motor1) {
            delete motor1;
        }
    }
};

void printUsage(const char* program_name) {
    std::cout << "用法: " << program_name << " [模式] [时长] [控制频率]" << std::endl;
    std::cout << "模式选项:" << std::endl;
    std::cout << "  0 - 速度环模式" << std::endl;
    std::cout << "  1 - 电流环模式" << std::endl;
    std::cout << "  2 - 位置环模式" << std::endl;
    std::cout << "  3 - 自动切换模式（默认）" << std::endl;
    std::cout << "时长: 测试时长（秒），默认30秒" << std::endl;
    std::cout << "控制频率: 控制指令频率(Hz)，默认5Hz" << std::endl;
    std::cout << "示例:" << std::endl;
    std::cout << "  " << program_name << " 0 15 10  # 速度环模式测试15秒，10Hz控制频率" << std::endl;
    std::cout << "  " << program_name << " 1 30     # 电流环模式测试30秒，默认5Hz" << std::endl;
}

int main(int argc, char* argv[]) {
    int test_mode = 3;  // 默认自动切换模式
    int duration = 30;  // 默认30秒
    int control_freq = 5;  // 默认5Hz控制频率
    
    // 解析命令行参数
    if (argc > 1) {
        if (std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help") {
            printUsage(argv[0]);
            return 0;
        }
        
        test_mode = std::atoi(argv[1]);
        if (test_mode < 0 || test_mode > 3) {
            std::cerr << "错误：无效的测试模式 " << test_mode << std::endl;
            printUsage(argv[0]);
            return -1;
        }
    }
    
    if (argc > 2) {
        duration = std::atoi(argv[2]);
        if (duration <= 0) {
            std::cerr << "错误：无效的测试时长 " << duration << std::endl;
            return -1;
        }
    }
    
    if (argc > 3) {
        control_freq = std::atoi(argv[3]);
        if (control_freq <= 0 || control_freq > 100) {
            std::cerr << "错误：无效的控制频率 " << control_freq << " Hz（范围: 1-100Hz）" << std::endl;
            return -1;
        }
    }
    
    std::cout << "新型CAN电机测试程序" << std::endl;
    std::cout << "注意：请确保CAN总线已正确配置并连接电机" << std::endl;
    
    const char* mode_names[] = {"速度环", "电流环", "位置环", "自动切换"};
    std::cout << "测试模式: " << mode_names[test_mode] << std::endl;
    std::cout << "测试时长: " << duration << "秒" << std::endl;
    std::cout << "控制频率: " << control_freq << " Hz" << std::endl;
    
    NewMotorTest test(duration * 1000, control_freq);  // 转换为毫秒，传入控制频率
    
    if (!test.initialize()) {
        std::cerr << "测试初始化失败！" << std::endl;
        return -1;
    }
    
    try {
        test.runTest(test_mode);
    } catch (const std::exception& e) {
        std::cerr << "测试过程中发生异常: " << e.what() << std::endl;
        return -1;
    }
    
    std::cout << "测试程序正常结束" << std::endl;
    return 0;
}
