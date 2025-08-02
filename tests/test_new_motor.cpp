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
    
    // CAN相关对象
    NewCANMotor* motor1;
    CAN_HAL* can_hal;
    
    // 时间相关
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point pattern_start_time;
    const int pattern_period_ms = 5000;    // 4秒周期
    const float velocity_amplitude = 50.0f; // 速度幅值 ±50RPM
    const float current_amplitude = 0.5f;   // 电流幅值 ±0.5A
    const float position_range = 180.0f;    // 位置范围 0~180°
    
public:
    NewMotorTest(int duration_ms = 30000) : test_duration_ms(duration_ms), motor_enabled(false), 
                     current_target_velocity(0.0f), current_target_current(0.0f), current_target_position(0.0f) {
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
        std::cout << "测试电机ID: 1" << std::endl;
        std::cout << "测试时长: " << test_duration_ms/1000 << "秒" << std::endl;
        std::cout << "协议版本: 官方M15系列电机协议" << std::endl;
        std::cout << "反馈标识符: 0x" << std::hex << (0x96 + 1) << std::dec << " (电机1)" << std::endl;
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
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        return true;
    }
    
    void runTest(int test_mode = 3) {
        start_time = std::chrono::steady_clock::now();
        pattern_start_time = start_time;
        
        std::cout << "\n=== 开始电机测试 ===" << std::endl;
        std::cout << "时间(s),模式,电机目标,电机反馈" << std::endl;
        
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
            
            // 生成控制信号
            auto pattern_elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - pattern_start_time).count();
            
            generateControlSignals(test_phase, pattern_elapsed_ms);
            
            // 更新电机状态
            motor1->update();
            
            // 输出状态信息
            printStatus(elapsed_ms / 1000.0f, test_phase);
            
            // 控制循环频率
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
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
                motor1->setTargetVelocity(current_target_velocity);
                break;
            }
            
            case 1: // 电流环测试
            {
                current_target_current = current_amplitude * sin_wave;
                motor1->setTargetCurrent(current_target_current);
                break;
            }
            
            case 2: // 位置环测试
            {
                current_target_position = position_range * (0.5f + 0.5f * sin_wave);
                motor1->setTargetPosition(current_target_position);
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
                std::cout << current_target_velocity << ","
                          << motor1->getCurrentVelocity();
                break;
                
            case 1: // 电流环
                std::cout << current_target_current << ","
                          << motor1->getCurrentCurrent();
                break;
                
            case 2: // 位置环
                std::cout << current_target_position << ","
                          << motor1->getCurrentPosition();
                break;
        }
        
        std::cout << std::endl;
        
        // 每5秒输出一次详细状态
        if (static_cast<int>(time_s) % 2 == 0 && 
            static_cast<int>(time_s * 10) % 20 == 0) {
            printDetailedStatus();
        }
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
    std::cout << "用法: " << program_name << " [模式] [时长]" << std::endl;
    std::cout << "模式选项:" << std::endl;
    std::cout << "  0 - 速度环模式" << std::endl;
    std::cout << "  1 - 电流环模式" << std::endl;
    std::cout << "  2 - 位置环模式" << std::endl;
    std::cout << "  3 - 自动切换模式（默认）" << std::endl;
    std::cout << "时长: 测试时长（秒），默认30秒" << std::endl;
    std::cout << "示例:" << std::endl;
    std::cout << "  " << program_name << " 0 15    # 速度环模式测试15秒" << std::endl;
    std::cout << "  " << program_name << " 1       # 电流环模式测试30秒" << std::endl;
}

int main(int argc, char* argv[]) {
    int test_mode = 3;  // 默认自动切换模式
    int duration = 30;  // 默认30秒
    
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
    
    std::cout << "新型CAN电机测试程序" << std::endl;
    std::cout << "注意：请确保CAN总线已正确配置并连接电机" << std::endl;
    
    const char* mode_names[] = {"速度环", "电流环", "位置环", "自动切换"};
    std::cout << "测试模式: " << mode_names[test_mode] << std::endl;
    std::cout << "测试时长: " << duration << "秒" << std::endl;
    
    NewMotorTest test(duration * 1000);  // 转换为毫秒
    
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
