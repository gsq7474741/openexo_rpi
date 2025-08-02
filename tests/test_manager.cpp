/*
 * 测试管理程序 - 树莓派版本
 * 统一管理所有硬件组件测试程序
 * 提供菜单式选择和批量测试功能
 */

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <map>

class TestManager {
private:
    std::map<std::string, std::string> test_descriptions = {
        {"fsr", "FSR足底压力传感器测试"},
        {"motor", "CAN电机控制测试"},
        {"new_motor", "新型CAN电机控制测试"},
        {"imu", "BNO055 IMU惯性传感器测试"},
        {"torque", "扭矩传感器测试"},
        {"led", "RGB状态LED测试"},
        {"all", "运行所有测试"}
    };
    
public:
    void showMenu() {
        std::cout << "\n=== OpenExo 硬件测试管理器 ===" << std::endl;
        std::cout << "请选择要运行的测试:" << std::endl;
        
        for (const auto& test : test_descriptions) {
            std::cout << "  " << test.first << " - " << test.second << std::endl;
        }
        
        std::cout << "  quit - 退出程序" << std::endl;
        std::cout << "\n输入选择: ";
    }
    
    bool runTest(const std::string& test_name) {
        if (test_name == "quit") {
            return false;
        }
        
        if (test_descriptions.find(test_name) == test_descriptions.end()) {
            std::cout << "未知的测试: " << test_name << std::endl;
            return true;
        }
        
        std::cout << "\n正在启动: " << test_descriptions[test_name] << std::endl;
        std::cout << "注意: 这将启动独立的测试程序" << std::endl;
        std::cout << "使用Ctrl+C可以停止测试并返回菜单" << std::endl;
        
        std::string command;
        if (test_name == "fsr") {
            command = "./test_fsr";
        } else if (test_name == "motor") {
            command = "./test_motor";
        } else if (test_name == "new_motor") {
            command = "./test_new_motor";
        } else if (test_name == "imu") {
            command = "./test_imu";
        } else if (test_name == "torque") {
            command = "./test_torque_sensor";
        } else if (test_name == "led") {
            command = "./test_led";
        } else if (test_name == "all") {
            std::cout << "批量测试功能尚未实现" << std::endl;
            return true;
        }
        
        std::cout << "执行命令: " << command << std::endl;
        std::cout << "请手动运行: " << command << std::endl;
        std::cout << "按Enter键返回菜单...";
        std::cin.ignore();
        std::cin.get();
        
        return true;
    }
    
    void run() {
        std::cout << "OpenExo 树莓派硬件测试管理器" << std::endl;
        std::cout << "移植自Arduino systemCheck测试程序" << std::endl;
        
        std::string input;
        while (true) {
            showMenu();
            std::getline(std::cin, input);
            
            if (!runTest(input)) {
                break;
            }
        }
        
        std::cout << "测试管理器退出" << std::endl;
    }
};

int main() {
    try {
        TestManager manager;
        manager.run();
    } catch (const std::exception& e) {
        std::cerr << "测试管理器错误: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
