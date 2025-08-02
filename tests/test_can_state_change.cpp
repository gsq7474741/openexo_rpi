/*
 * CAN状态变化精确测试
 * 验证CAN_HAL是否真的能够改变接口状态
 */

#include <iostream>
#include <cstdlib>
#include <string>
#include <cstdint>
#include "../include/hal/can_hal.h"

using namespace openexo::hal;

class CANStateTest {
private:
    std::string interface_name;
    uint32_t bitrate;
    
    // 检查接口是否UP
    bool isInterfaceUp() {
        std::string cmd = "ip link show " + interface_name + " | grep -q 'state UP'";
        return system(cmd.c_str()) == 0;
    }
    
    // 强制down接口
    bool forceInterfaceDown() {
        std::string cmd = "sudo ip link set " + interface_name + " down";
        return system(cmd.c_str()) == 0;
    }
    
public:
    CANStateTest(const std::string& interface = "can0", uint32_t br = 500000) 
        : interface_name(interface), bitrate(br) {}
    
    bool runTest() {
        std::cout << "=== CAN状态变化精确测试 ===" << std::endl;
        
        // 步骤1: 确保接口初始为DOWN状态
        std::cout << "\n步骤1: 强制接口DOWN" << std::endl;
        if (!forceInterfaceDown()) {
            std::cout << "❌ 无法强制接口DOWN" << std::endl;
            return false;
        }
        
        // 验证接口确实DOWN了
        if (isInterfaceUp()) {
            std::cout << "❌ 接口仍然是UP状态，无法继续测试" << std::endl;
            return false;
        }
        std::cout << "✅ 接口已确认DOWN" << std::endl;
        
        // 步骤2: 使用CAN_HAL初始化
        std::cout << "\n步骤2: 使用CAN_HAL初始化" << std::endl;
        
        // 确保CAN_HAL未初始化
        if (CAN_HAL::isInitialized()) {
            CAN_HAL::close();
        }
        
        std::cout << "调用CAN_HAL::init()..." << std::endl;
        bool init_result = CAN_HAL::init(interface_name, bitrate);
        
        if (!init_result) {
            std::cout << "❌ CAN_HAL初始化失败" << std::endl;
            return false;
        }
        std::cout << "✅ CAN_HAL初始化返回成功" << std::endl;
        
        // 步骤3: 检查接口是否真的UP了
        std::cout << "\n步骤3: 验证接口状态" << std::endl;
        
        if (isInterfaceUp()) {
            std::cout << "✅ 接口成功变为UP状态" << std::endl;
            std::cout << "🎉 CAN_HAL确实能够启动CAN接口！" << std::endl;
        } else {
            std::cout << "❌ 接口仍然是DOWN状态" << std::endl;
            std::cout << "💡 CAN_HAL无法真正启动CAN接口" << std::endl;
        }
        
        // 步骤4: 显示详细状态信息
        std::cout << "\n步骤4: 显示详细状态信息" << std::endl;
        std::string status_cmd = "ip -details link show " + interface_name;
        std::cout << "执行: " << status_cmd << std::endl;
        system(status_cmd.c_str());
        
        // 清理
        CAN_HAL::close();
        
        return isInterfaceUp();
    }
};

int main() {
    CANStateTest test;
    bool success = test.runTest();
    
    std::cout << "\n=== 最终结论 ===" << std::endl;
    if (success) {
        std::cout << "✅ CAN_HAL能够成功启动CAN接口" << std::endl;
    } else {
        std::cout << "❌ CAN_HAL无法启动CAN接口，可能存在权限问题" << std::endl;
    }
    
    return success ? 0 : -1;
}
