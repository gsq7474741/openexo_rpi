#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <sstream>
#include <thread>
#include <chrono>
#include <iomanip>
#include <algorithm>
#include <mutex>
#include <atomic>
#include <memory>
#include "motor/new_can_motor.h"
#include "hal/can_hal.h"

using namespace openexo::motor;
using namespace openexo::hal;

class InteractiveMotorController {
private:
    std::map<uint8_t, std::unique_ptr<NewCANMotor>> motors;
    std::mutex mutex_;
    std::atomic<bool> running_{true};
    std::thread feedback_thread_;
    
    // 显示状态的标志
    bool show_feedback_ = true;
    
public:
    InteractiveMotorController() {
        // 启动反馈显示线程
        feedback_thread_ = std::thread(&InteractiveMotorController::feedbackLoop, this);
    }
    
    ~InteractiveMotorController() {
        running_ = false;
        if (feedback_thread_.joinable()) {
            feedback_thread_.join();
        }
        
        // 清理所有电机
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& pair : motors) {
            pair.second->cleanup();
        }
    }
    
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
        std::lock_guard<std::mutex> lock(motors_mutex_);
        
        if (motor_map_.find(motor_id) != motor_map_.end()) {
            std::cout << "⚠️  电机ID " << static_cast<int>(motor_id) << " 已存在" << std::endl;
            return;
        }
        
        auto motor = std::make_unique<NewCANMotor>(motor_id);
        if (motor->initialize()) {
            motor_map_[motor_id] = std::move(motor);
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) << " 添加成功" << std::endl;
        } else {
            std::cerr << "❌ 电机ID " << static_cast<int>(motor_id) << " 初始化失败" << std::endl;
        }
    }
    
    void removeMotor(uint8_t motor_id) {
        std::lock_guard<std::mutex> lock(motors_mutex_);
        
        auto it = motor_map_.find(motor_id);
        if (it != motor_map_.end()) {
            it->second->cleanup();
            motor_map_.erase(it);
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) << " 已移除" << std::endl;
        } else {
            std::cout << "⚠️  电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    void enableMotor(uint8_t motor_id) {
        std::lock_guard<std::mutex> lock(motors_mutex_);
        
        auto it = motor_map_.find(motor_id);
        if (it != motor_map_.end()) {
            it->second->enable();
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) << " 已使能" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    void disableMotor(uint8_t motor_id) {
        std::lock_guard<std::mutex> lock(motors_mutex_);
        
        auto it = motor_map_.find(motor_id);
        if (it != motor_map_.end()) {
            it->second->disable();
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) << " 已失能" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    void setVelocity(uint8_t motor_id, float velocity) {
        std::lock_guard<std::mutex> lock(motors_mutex_);
        
        auto it = motor_map_.find(motor_id);
        if (it != motor_map_.end()) {
            it->second->setVelocityControl(velocity);
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) 
                      << " 速度设置为 " << velocity << " rpm" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    void setCurrent(uint8_t motor_id, float current) {
        std::lock_guard<std::mutex> lock(motors_mutex_);
        
        auto it = motor_map_.find(motor_id);
        if (it != motor_map_.end()) {
            it->second->setCurrentControl(current);
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) 
                      << " 电流设置为 " << current << " A" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    void setPosition(uint8_t motor_id, float position) {
        std::lock_guard<std::mutex> lock(motors_mutex_);
        
        auto it = motor_map_.find(motor_id);
        if (it != motor_map_.end()) {
            it->second->setPositionControl(position);
            std::cout << "✅ 电机ID " << static_cast<int>(motor_id) 
                      << " 位置设置为 " << position << " 度" << std::endl;
        } else {
            std::cout << "❌ 电机ID " << static_cast<int>(motor_id) << " 不存在" << std::endl;
        }
    }
    
    void listMotors() {
        std::lock_guard<std::mutex> lock(motors_mutex_);
        
        if (motor_map_.empty()) {
            std::cout << "📋 当前无电机连接" << std::endl;
            return;
        }
        
        std::cout << "📋 当前连接的电机：" << std::endl;
        for (const auto& pair : motor_map_) {
            std::cout << "  - 电机ID: " << static_cast<int>(pair.first) << std::endl;
        }
    }
    
    void toggleFeedback() {
        show_feedback_ = !show_feedback_;
        std::cout << (show_feedback_ ? "✅ 反馈显示已开启" : "⏸️  反馈显示已关闭") << std::endl;
    }
    
    void showStatus() {
        std::lock_guard<std::mutex> lock(motors_mutex_);
        
        if (motor_map_.empty()) {
            std::cout << "📈 当前无电机连接" << std::endl;
            return;
        }
        
        std::cout << "\n📈 电机状态总览：" << std::endl;
        std::cout << std::setw(4) << "ID" 
                  << std::setw(10) << "速度(rpm)" 
                  << std::setw(10) << "电流(A)" 
                  << std::setw(10) << "位置(°)" 
                  << std::setw(8) << "状态" << std::endl;
        std::cout << std::string(42, '-') << std::endl;
        
        for (const auto& pair : motor_map_) {
            auto& motor = pair.second;
            motor->update();  // 更新反馈数据
            
            std::cout << std::setw(4) << static_cast<int>(pair.first)
                      << std::setw(10) << std::fixed << std::setprecision(1) << motor->getCurrentVelocity()
                      << std::setw(10) << std::fixed << std::setprecision(2) << motor->getCurrentCurrent()
                      << std::setw(10) << std::fixed << std::setprecision(1) << motor->getCurrentPosition()
                      << std::setw(8) << (motor->isEnabled() ? "使能" : "失能") << std::endl;
        }
        std::cout << std::endl;
    }
    
    void feedbackLoop() {
        while (running_) {
            if (show_feedback_ && !motor_map_.empty()) {
                // 清屏并显示状态（可选）
                // system("clear");
                showStatus();
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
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
        std::cout << "feedback              - 切换反馈显示" << std::endl;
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
        
        while (running_) {
            std::cout << "motor> ";
            std::getline(std::cin, input);
            
            if (input.empty()) continue;
            
            std::istringstream iss(input);
            std::string command;
            iss >> command;
            
            // 转换为小写
            std::transform(command.begin(), command.end(), command.begin(), ::tolower);
            
            if (command == "quit" || command == "exit") {
                running_ = false;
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
            } else if (command == "feedback") {
                toggleFeedback();
            } else {
                std::cout << "❌ 未知命令: " << command << " (输入 'help' 查看帮助)" << std::endl;
            }
        }
        
        std::cout << "👋 程序退出" << std::endl;
    }
};

int main() {
    InteractiveMotorController controller;
    
    if (!controller.initialize()) {
        return 1;
    }
    
    controller.run();
    return 0;
}
