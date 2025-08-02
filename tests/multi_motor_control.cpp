#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <sstream>
#include <thread>
#include <chrono>
#include <iomanip>
#include <algorithm>
#include <memory>
#include "motor/new_can_motor.h"
#include "hal/can_hal.h"

using namespace openexo::motor;
using namespace openexo::hal;

class MultiMotorController {
private:
    std::vector<std::unique_ptr<NewCANMotor>> motorList;
    std::map<uint8_t, int> motorIndexMap;  // ID到索引的映射
    
public:
    bool initialize() {
        std::cout << "=== 交互式多电机控制程序 ===" << std::endl;
        std::cout << "正在初始化CAN接口..." << std::endl;
        
        if (!CAN_HAL::init("can0", 500000)) {
            std::cerr << "❌ CAN接口初始化失败！" << std::endl;
            return false;
        }
        
        std::cout << "✅ CAN接口初始化成功" << std::endl;
        return true;
    }
    
    void addMotor(uint8_t motor_id) {
        // 检查是否已存在
        if (motor_index_map.find(motor_id) != motor_index_map.end()) {
            std::cout << "⚠️  电机ID " << static_cast<int>(motor_id) << " 已存在" << std::endl;
            return;
        }
        
        auto motor = std::make_unique<NewCANMotor>(motor_id);
        if (motor->initialize()) {
            int index = motor_list.size();
            motor_list.push_back(std::move(motor));
            motor_index_map[motor_id] = index;
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) << " 添加成功" << std::endl;
        } else {
            std::cerr << "❌ 电机ID " << static_cast<int>(motor_id) << " 初始化失败" << std::endl;
        }
    }
    
    void removeMotor(uint8_t motor_id) {
        auto it = motor_index_map.find(motor_id);
        if (it != motor_index_map.end()) {
            int index = it->second;
            motor_list[index]->cleanup();
            motor_list.erase(motor_list.begin() + index);
            motor_index_map.erase(it);
            
            // 更新索引映射
            for (auto& pair : motor_index_map) {
                if (pair.second > index) {
                    pair.second--;
                }
            }
            
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) << " 已移除" << std::endl;
        } else {
            std::cout << "⚠️  电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    NewCANMotor* getMotor(uint8_t motor_id) {
        auto it = motor_index_map.find(motor_id);
        if (it != motor_index_map.end()) {
            return motor_list[it->second].get();
        }
        return nullptr;
    }
    
    void enableMotor(uint8_t motor_id) {
        NewCANMotor* motor = getMotor(motor_id);
        if (motor) {
            motor->enable();
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) << " 已使能" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    void disableMotor(uint8_t motor_id) {
        NewCANMotor* motor = getMotor(motor_id);
        if (motor) {
            motor->disable();
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) << " 已失能" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    void setVelocity(uint8_t motor_id, float velocity) {
        NewCANMotor* motor = getMotor(motor_id);
        if (motor) {
            motor->setVelocityControl(velocity);
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) 
                      << " 速度设置为 " << velocity << " rpm" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    void setCurrent(uint8_t motor_id, float current) {
        NewCANMotor* motor = getMotor(motor_id);
        if (motor) {
            motor->setCurrentControl(current);
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) 
                      << " 电流设置为 " << current << " A" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    void setPosition(uint8_t motor_id, float position) {
        NewCANMotor* motor = getMotor(motor_id);
        if (motor) {
            motor->setPositionControl(position);
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) 
                      << " 位置设置为 " << position << " 度" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    void listMotors() {
        if (motor_list.empty()) {
            std::cout << "📋 当前无电机连接" << std::endl;
            return;
        }
        
        std::cout << "📋 当前连接的电机：" << std::endl;
        for (const auto& pair : motor_index_map) {
            std::cout << "  - 电机ID: " << static_cast<int>(pair.first) << std::endl;
        }
    }
    
    void showStatus() {
        if (motor_list.empty()) {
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
        
        for (const auto& pair : motor_index_map) {
            uint8_t motor_id = pair.first;
            int index = pair.second;
            auto& motor = motor_list[index];
            motor->update();  // 更新反馈数据
            
            std::cout << std::setw(4) << static_cast<int>(motor_id)
                      << std::setw(10) << std::fixed << std::setprecision(1) << motor->getCurrentVelocity()
                      << std::setw(10) << std::fixed << std::setprecision(2) << motor->getCurrentCurrent()
                      << std::setw(10) << std::fixed << std::setprecision(1) << motor->getCurrentPosition()
                      << std::setw(8) << (motor->isEnabled() ? "使能" : "失能") << std::endl;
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
        
        // 清理所有电机
        for (auto& motor : motor_list) {
            motor->cleanup();
        }
    }
};

int main() {
    MultiMotorController controller;
    
    if (!controller.initialize()) {
        return 1;
    }
    
    controller.run();
    return 0;
}
