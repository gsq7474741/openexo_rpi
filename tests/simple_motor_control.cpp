#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <memory>
#include "motor/new_can_motor.h"
#include "hal/can_hal.h"

using namespace openexo::motor;
using namespace openexo::hal;

// 简单的电机管理器，最多支持8个电机
class SimpleMotorManager {
private:
    std::unique_ptr<NewCANMotor> motors[8];  // 使用数组避免STL容器问题
    bool motorActive[8];  // 标记哪些电机是活跃的
    
public:
    SimpleMotorManager() {
        // 初始化所有电机为非活跃状态
        for (int i = 0; i < 8; i++) {
            motorActive[i] = false;
        }
    }
    
    ~SimpleMotorManager() {
        // 清理所有电机
        for (int i = 0; i < 8; i++) {
            if (motorActive[i] && motors[i]) {
                motors[i]->cleanup();
            }
        }
    }
    
    bool initialize() {
        std::cout << "=== 简单多电机控制程序 ===" << std::endl;
        std::cout << "正在初始化CAN接口..." << std::endl;
        
        if (!CAN_HAL::init("can0", 500000)) {
            std::cerr << "❌ CAN接口初始化失败！" << std::endl;
            return false;
        }
        
        std::cout << "✅ CAN接口初始化成功" << std::endl;
        return true;
    }
    
    void addMotor(uint8_t motorId) {
        if (motorId < 1 || motorId > 8) {
            std::cout << "❌ 电机ID必须在1-8范围内" << std::endl;
            return;
        }
        
        int index = motorId - 1;  // 转换为数组索引
        
        if (motorActive[index]) {
            std::cout << "⚠️  电机ID " << static_cast<int>(motorId) << " 已存在" << std::endl;
            return;
        }
        
        motors[index] = std::make_unique<NewCANMotor>(motorId);
        if (motors[index]->initialize()) {
            motorActive[index] = true;
            std::cout << "✅ 电机ID " << static_cast<int>(motorId) << " 添加成功" << std::endl;
        } else {
            std::cerr << "❌ 电机ID " << static_cast<int>(motorId) << " 初始化失败" << std::endl;
            motors[index].reset();
        }
    }
    
    void removeMotor(uint8_t motorId) {
        if (motorId < 1 || motorId > 8) {
            std::cout << "❌ 电机ID必须在1-8范围内" << std::endl;
            return;
        }
        
        int index = motorId - 1;
        
        if (!motorActive[index]) {
            std::cout << "⚠️  电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
            return;
        }
        
        motors[index]->cleanup();
        motors[index].reset();
        motorActive[index] = false;
        std::cout << "✅ 电机ID " << static_cast<int>(motorId) << " 已移除" << std::endl;
    }
    
    NewCANMotor* getMotor(uint8_t motorId) {
        if (motorId < 1 || motorId > 8) {
            return nullptr;
        }
        
        int index = motorId - 1;
        if (motorActive[index]) {
            return motors[index].get();
        }
        return nullptr;
    }
    
    void enableMotor(uint8_t motorId) {
        NewCANMotor* motor = getMotor(motorId);
        if (motor) {
            motor->enable();
            std::cout << "✅ 电机ID " << static_cast<int>(motorId) << " 已使能" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
        }
    }
    
    void disableMotor(uint8_t motorId) {
        NewCANMotor* motor = getMotor(motorId);
        if (motor) {
            motor->disable();
            std::cout << "✅ 电机ID " << static_cast<int>(motorId) << " 已失能" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
        }
    }
    
    void setVelocity(uint8_t motorId, float velocity) {
        NewCANMotor* motor = getMotor(motorId);
        if (motor) {
            motor->setVelocityControl(velocity);
            std::cout << "✅ 电机ID " << static_cast<int>(motorId) 
                      << " 速度设置为 " << velocity << " rpm" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
        }
    }
    
    void setCurrent(uint8_t motorId, float current) {
        NewCANMotor* motor = getMotor(motorId);
        if (motor) {
            motor->setCurrentControl(current);
            std::cout << "✅ 电机ID " << static_cast<int>(motorId) 
                      << " 电流设置为 " << current << " A" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
        }
    }
    
    void setPosition(uint8_t motorId, float position) {
        NewCANMotor* motor = getMotor(motorId);
        if (motor) {
            motor->setPositionControl(position);
            std::cout << "✅ 电机ID " << static_cast<int>(motorId) 
                      << " 位置设置为 " << position << " 度" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motorId) << " 不存在" << std::endl;
        }
    }
    
    void listMotors() {
        bool hasMotors = false;
        std::cout << "📋 当前连接的电机：" << std::endl;
        
        for (int i = 0; i < 8; i++) {
            if (motorActive[i]) {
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
            if (motorActive[i]) {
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
            if (motorActive[i] && motors[i]) {
                motors[i]->update();  // 更新反馈数据
                
                std::cout << std::setw(4) << (i + 1)
                          << std::setw(10) << std::fixed << std::setprecision(1) << motors[i]->getCurrentVelocity()
                          << std::setw(10) << std::fixed << std::setprecision(2) << motors[i]->getCurrentCurrent()
                          << std::setw(10) << std::fixed << std::setprecision(1) << motors[i]->getCurrentPosition()
                          << std::setw(8) << (motors[i]->isEnabled() ? "使能" : "失能") << std::endl;
            }
        }
        std::cout << std::endl;
    }
    
    void showHelp() {
        std::cout << "\n=== 命令帮助 ===" << std::endl;
        std::cout << "add <id>              - 添加电机 (ID: 1-8)" << std::endl;
        std::cout << "remove <id>           - 移除电机" << std::endl;
        std::cout << "enable <id>           - 使能电机" << std::endl;
        std::cout << "disable <id>          - 失能电机" << std::endl;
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
        std::cout << "  vel 1 100           - 设置电机1速度为100rpm" << std::endl;
        std::cout << "  cur 2 0.5           - 设置电机2电流为0.5A" << std::endl;
        std::cout << "  pos 1 90            - 设置电机1位置为90度" << std::endl;
        std::cout << std::endl;
    }
    
    void run() {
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
            } else if (command == "list") {
                listMotors();
            } else if (command == "status") {
                showStatus();
            } else {
                std::cout << "❌ 未知命令: " << command << " (输入 'help' 查看帮助)" << std::endl;
            }
        }
        
        std::cout << "👋 程序退出" << std::endl;
    }
};

int main() {
    SimpleMotorManager manager;
    
    if (!manager.initialize()) {
        return 1;
    }
    
    manager.run();
    return 0;
}
