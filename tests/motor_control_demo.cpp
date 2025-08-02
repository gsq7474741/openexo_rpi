#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include "motor/new_can_motor.h"
#include "hal/can_hal.h"

// 全局电机指针数组，避免类成员变量冲突
openexo::NewCANMotor* g_motors[8] = {nullptr};
bool g_motor_active[8] = {false};

// 全局CAN_HAL实例
openexo::hal::CAN_HAL* g_can_hal = nullptr;

void showHelp() {
    std::cout << "\n=== 多电机控制演示程序 ===" << std::endl;
    std::cout << "add <id>              - 添加电机 (ID: 1-8)" << std::endl;
    std::cout << "remove <id>           - 移除电机" << std::endl;
    std::cout << "enable <id>           - 使能电机" << std::endl;
    std::cout << "disable <id>          - 失能电机" << std::endl;
    std::cout << "mode <id> <mode>      - 设置控制模式 (current/velocity/position)" << std::endl;
    std::cout << "vel <id> <speed>      - 设置速度控制 (rpm)" << std::endl;
    std::cout << "cur <id> <current>    - 设置电流控制 (A)" << std::endl;
    std::cout << "pos <id> <position>   - 设置位置控制 (度)" << std::endl;
    std::cout << "list                  - 列出所有电机" << std::endl;
    std::cout << "status                - 显示电机状态" << std::endl;
    std::cout << "help                  - 显示帮助" << std::endl;
    std::cout << "quit                  - 退出程序" << std::endl;
    std::cout << "\n示例：" << std::endl;
    std::cout << "  add 1               - 添加ID为1的电机" << std::endl;
    std::cout << "  enable 1            - 使能电机1" << std::endl;
    std::cout << "  mode 1 velocity     - 设置电机1为速度环模式" << std::endl;
    std::cout << "  vel 1 100           - 设置电机1速度为100rpm" << std::endl;
    std::cout << "  mode 2 current      - 设置电机2为电流环模式" << std::endl;
    std::cout << "  cur 2 0.5           - 设置电机2电流为0.5A" << std::endl;
    std::cout << "  mode 1 position     - 设置电机1为位置环模式" << std::endl;
    std::cout << "  pos 1 90            - 设置电机1位置为90度" << std::endl;
    std::cout << std::endl;
}

void addMotor(uint8_t motorId) {
    if (motorId < 1 || motorId > 8) {
        std::cout << "❌ 电机ID必须在1-8范围内" << std::endl;
        return;
    }
    
    int index = motorId - 1;
    
    if (g_motor_active[index]) {
        std::cout << "⚠️  电机ID " << static_cast<int>(motorId) << " 已存在" << std::endl;
        return;
    }
    
    g_motors[index] = new openexo::NewCANMotor(motorId, g_can_hal);
    if (g_motors[index]->init()) {
        g_motor_active[index] = true;
        std::cout << "✅ 电机ID " << static_cast<int>(motorId) << " 添加成功" << std::endl;
    } else {
        std::cerr << "❌ 电机ID " << static_cast<int>(motorId) << " 初始化失败" << std::endl;
        delete g_motors[index];
        g_motors[index] = nullptr;
    }
}

void removeMotor(uint8_t motorId) {
    if (motorId < 1 || motorId > 8) {
        std::cout << "❌ 电机ID必须在1-8范围内" << std::endl;
        return;
    }
    
    int index = motorId - 1;
    
    if (!g_motor_active[index]) {
        std::cout << "⚠️  电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
        return;
    }
    
    // NewCANMotor没有cleanup方法，直接删除即可
    delete g_motors[index];
    g_motors[index] = nullptr;
    g_motor_active[index] = false;
    std::cout << "✅ 电机ID " << static_cast<int>(motorId) << " 已移除" << std::endl;
}

openexo::NewCANMotor* getMotor(uint8_t motorId) {
    if (motorId < 1 || motorId > 8) {
        return nullptr;
    }
    
    int index = motorId - 1;
    if (g_motor_active[index]) {
        return g_motors[index];
    }
    return nullptr;
}

void enableMotor(uint8_t motorId) {
    openexo::NewCANMotor* motor = getMotor(motorId);
    if (motor) {
        motor->setEnabled(true);
        std::cout << "✅ 电机ID " << static_cast<int>(motorId) << " 已使能" << std::endl;
    } else {
        std::cout << "❌ 电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
    }
}

void disableMotor(uint8_t motorId) {
    openexo::NewCANMotor* motor = getMotor(motorId);
    if (motor) {
        motor->setEnabled(false);
        std::cout << "✅ 电机ID " << static_cast<int>(motorId) << " 已失能" << std::endl;
    } else {
        std::cout << "❌ 电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
    }
}

void setVelocity(uint8_t motorId, float velocity) {
    openexo::NewCANMotor* motor = getMotor(motorId);
    if (motor) {
        motor->setTargetVelocity(velocity);
        std::cout << "✅ 电机ID " << static_cast<int>(motorId) 
                  << " 速度设置为 " << velocity << " rpm" << std::endl;
    } else {
        std::cout << "❌ 电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
    }
}

void setCurrent(uint8_t motorId, float current) {
    openexo::NewCANMotor* motor = getMotor(motorId);
    if (motor) {
        motor->setTargetCurrent(current);
        std::cout << "✅ 电机ID " << static_cast<int>(motorId) 
                  << " 电流设置为 " << current << " A" << std::endl;
    } else {
        std::cout << "❌ 电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
    }
}

void setPosition(uint8_t motorId, float position) {
    openexo::NewCANMotor* motor = getMotor(motorId);
    if (motor) {
        motor->setTargetPosition(position);
        std::cout << "✅ 电机ID " << static_cast<int>(motorId) 
                  << " 位置设置为 " << position << " 度" << std::endl;
    } else {
        std::cout << "❌ 电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
    }
}

void setMode(uint8_t motorId, const std::string& modeStr) {
    openexo::NewCANMotor* motor = getMotor(motorId);
    if (!motor) {
        std::cout << "❌ 电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
        return;
    }
    
    openexo::NewMotorMode mode;
    std::string modeName;
    
    if (modeStr == "current") {
        mode = openexo::NewMotorMode::CURRENT_LOOP;
        modeName = "电流环";
    } else if (modeStr == "velocity") {
        mode = openexo::NewMotorMode::VELOCITY_LOOP;
        modeName = "速度环";
    } else if (modeStr == "position") {
        mode = openexo::NewMotorMode::POSITION_LOOP;
        modeName = "位置环";
    } else {
        std::cout << "❌ 无效的模式: " << modeStr << std::endl;
        std::cout << "   支持的模式: current, velocity, position" << std::endl;
        return;
    }
    
    if (motor->setMode(mode)) {
        std::cout << "✅ 电机ID " << static_cast<int>(motorId) 
                  << " 模式设置为 " << modeName << std::endl;
    } else {
        std::cout << "❌ 电机ID " << static_cast<int>(motorId) 
                  << " 模式设置失败" << std::endl;
    }
}

void listMotors() {
    bool hasMotors = false;
    std::cout << "📋 当前连接的电机：" << std::endl;
    
    for (int i = 0; i < 8; i++) {
        if (g_motor_active[i]) {
            std::cout << "  - 电机ID: " << (i + 1) << std::endl;
            hasMotors = true;
        }
    }
    
    if (!hasMotors) {
        std::cout << "  (无电机连接)" << std::endl;
    }
}

void showStatus() {
    bool hasMotors = false;
    
    for (int i = 0; i < 8; i++) {
        if (g_motor_active[i]) {
            hasMotors = true;
            break;
        }
    }
    
    if (!hasMotors) {
        std::cout << "📊 当前无电机连接" << std::endl;
        return;
    }
    
    std::cout << "\n📊 电机状态总览：" << std::endl;
    std::cout << std::setw(4) << "ID" 
              << std::setw(10) << "速度(rpm)" 
              << std::setw(10) << "电流(A)" 
              << std::setw(10) << "位置(°)" 
              << std::setw(8) << "状态" << std::endl;
    std::cout << std::string(42, '-') << std::endl;
    
    for (int i = 0; i < 8; i++) {
        if (g_motor_active[i] && g_motors[i]) {
            g_motors[i]->update();  // 更新反馈数据
            
            std::cout << std::setw(4) << (i + 1)
                      << std::setw(10) << std::fixed << std::setprecision(1) << g_motors[i]->getCurrentVelocity()
                      << std::setw(10) << std::fixed << std::setprecision(2) << g_motors[i]->getCurrentCurrent()
                      << std::setw(10) << std::fixed << std::setprecision(1) << g_motors[i]->getCurrentPosition()
                      << std::setw(8) << "运行中" << std::endl;
        }
    }
    std::cout << std::endl;
}

void cleanup() {
    // 清理所有电机
    for (int i = 0; i < 8; i++) {
        if (g_motor_active[i] && g_motors[i]) {
            // NewCANMotor没有cleanup方法，直接删除即可
            delete g_motors[i];
            g_motors[i] = nullptr;
            g_motor_active[i] = false;
        }
    }
}

int main() {
    std::cout << "=== 多电机控制演示程序 ===" << std::endl;
    std::cout << "正在初始化CAN接口..." << std::endl;
    
    if (!openexo::hal::CAN_HAL::init("can0", 500000)) {
        std::cerr << "❌ CAN接口初始化失败！" << std::endl;
        return 1;
    }
    
    // 创建CAN_HAL实例
    g_can_hal = new openexo::hal::CAN_HAL();
    
    // 验证CAN_HAL实例
    if (!g_can_hal) {
        std::cerr << "❌ CAN_HAL实例创建失败！" << std::endl;
        return 1;
    }
    
    std::cout << "✅ CAN接口初始化成功" << std::endl;
    
    std::string input;
    showHelp();
    
    while (true) {
        std::cout << "motor> ";
        std::getline(std::cin, input);
        
        if (input.empty()) continue;
        
        std::istringstream iss(input);
        std::string command;
        iss >> command;
        
        // 转换为小写
        std::transform(command.begin(), command.end(), command.begin(), ::tolower);
        
        if (command == "quit" || command == "exit") {
            break;
        } else if (command == "help") {
            showHelp();
        } else if (command == "add") {
            int id;
            if (iss >> id && id >= 1 && id <= 8) {
                addMotor(static_cast<uint8_t>(id));
            } else {
                std::cout << "❌ 请输入有效的电机ID (1-8)" << std::endl;
            }
        } else if (command == "remove") {
            int id;
            if (iss >> id && id >= 1 && id <= 8) {
                removeMotor(static_cast<uint8_t>(id));
            } else {
                std::cout << "❌ 请输入有效的电机ID (1-8)" << std::endl;
            }
        } else if (command == "enable") {
            int id;
            if (iss >> id && id >= 1 && id <= 8) {
                enableMotor(static_cast<uint8_t>(id));
            } else {
                std::cout << "❌ 请输入有效的电机ID (1-8)" << std::endl;
            }
        } else if (command == "disable") {
            int id;
            if (iss >> id && id >= 1 && id <= 8) {
                disableMotor(static_cast<uint8_t>(id));
            } else {
                std::cout << "❌ 请输入有效的电机ID (1-8)" << std::endl;
            }
        } else if (command == "vel" || command == "velocity") {
            int id;
            float velocity;
            if (iss >> id >> velocity && id >= 1 && id <= 8) {
                setVelocity(static_cast<uint8_t>(id), velocity);
            } else {
                std::cout << "❌ 用法: vel <id> <speed>" << std::endl;
            }
        } else if (command == "cur" || command == "current") {
            int id;
            float current;
            if (iss >> id >> current && id >= 1 && id <= 8) {
                setCurrent(static_cast<uint8_t>(id), current);
            } else {
                std::cout << "❌ 用法: cur <id> <current>" << std::endl;
            }
        } else if (command == "pos" || command == "position") {
            int id;
            float position;
            if (iss >> id >> position && id >= 1 && id <= 8) {
                setPosition(static_cast<uint8_t>(id), position);
            } else {
                std::cout << "❌ 用法: pos <id> <position>" << std::endl;
            }
        } else if (command == "mode") {
            int id;
            std::string mode;
            if (iss >> id >> mode && id >= 1 && id <= 8) {
                setMode(static_cast<uint8_t>(id), mode);
            } else {
                std::cout << "❌ 用法: mode <id> <mode>" << std::endl;
            }
        } else if (command == "list") {
            listMotors();
        } else if (command == "status") {
            showStatus();
        } else {
            std::cout << "❌ 未知命令: " << command << " (输入 'help' 查看帮助)" << std::endl;
        }
    }
    
    std::cout << "👋 程序退出" << std::endl;
    cleanup();
    
    // 清理CAN_HAL实例
    if (g_can_hal) {
        delete g_can_hal;
        g_can_hal = nullptr;
    }
    
    return 0;
}
