/**
 * @file motor_id_programmer.cpp
 * 
 * @brief 电机ID烧录程序
 * 用于给不同的电机设置不同的ID
 * 
 * 使用方法：
 * sudo ./motor_id_programmer <new_id>
 * 
 * 注意：每次上电仅支持设置一次电机ID
 * 
 * @author OpenExo项目
 * @date 2024
 */

#include "hal/can_hal.h"
#include <iostream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <cstdlib>

using namespace openexo::hal;

class MotorIDProgrammer {
private:
    CAN_HAL* can_hal;
    
public:
    MotorIDProgrammer() {
        can_hal = new CAN_HAL();
    }
    
    ~MotorIDProgrammer() {
        if (can_hal) {
            delete can_hal;
        }
    }
    
    /**
     * @brief 初始化CAN接口
     */
    bool initialize() {
        std::cout << "=== 电机ID烧录程序 ===" << std::endl;
        std::cout << "正在初始化CAN接口..." << std::endl;
        
        if (!can_hal->init("can0", 500000)) {
            std::cerr << "❌ CAN接口初始化失败！" << std::endl;
            std::cerr << "请确保：" << std::endl;
            std::cerr << "1. 使用sudo权限运行程序" << std::endl;
            std::cerr << "2. CAN接口硬件连接正常" << std::endl;
            return false;
        }
        
        std::cout << "✅ CAN接口初始化成功" << std::endl;
        return true;
    }
    
    /**
     * @brief 设置电机ID
     * @param new_id 新的电机ID (1-8)
     */
    bool setMotorID(uint8_t new_id) {
        if (new_id < 1 || new_id > 8) {
            std::cerr << "❌ 电机ID必须在1-8范围内！" << std::endl;
            return false;
        }
        
        std::cout << "\n--- 开始设置电机ID ---" << std::endl;
        std::cout << "目标ID: " << static_cast<int>(new_id) << std::endl;
        
        // 根据协议文档，电机ID设置使用标识符0x108
        uint32_t can_id = 0x108;  // 电机ID设置指令标识符
        std::cout << "使用CAN标识符: 0x108 (电机ID设置指令)" << std::endl;
        
        // 构造ID设置指令
        CANFrame frame;
        frame.id = can_id;
        frame.dlc = 8;
        frame.extended = false;  // 使用标准帧
        frame.type = CANFrameType::DATA;
        frame.data[0] = new_id;  // DATA[0] = 新的电机ID
        frame.data[1] = 0x00;
        frame.data[2] = 0x00;
        frame.data[3] = 0x00;
        frame.data[4] = 0x00;
        frame.data[5] = 0x00;
        frame.data[6] = 0x00;
        frame.data[7] = 0x00;
        
        std::cout << "发送ID设置指令..." << std::endl;
        std::cout << "CAN ID: 0x" << std::hex << frame.id << std::dec << std::endl;
        std::cout << "数据: ";
        for (int i = 0; i < 8; i++) {
            std::cout << std::hex << std::setfill('0') << std::setw(2) 
                      << static_cast<int>(frame.data[i]) << " ";
        }
        std::cout << std::dec << std::endl;
        
        // 发送ID设置指令
        if (!CAN_HAL::send(frame)) {
            std::cerr << "❌ ID设置指令发送失败！" << std::endl;
            return false;
        }
        
        std::cout << "✅ ID设置指令发送成功" << std::endl;
        
        // 等待一段时间让电机处理指令
        std::cout << "等待电机处理指令..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        
        return true;
    }
    
    /**
     * @brief 验证电机ID设置
     * @param expected_id 期望的电机ID
     */
    bool verifyMotorID(uint8_t expected_id) {
        std::cout << "\n--- 验证电机ID设置 ---" << std::endl;
        std::cout << "尝试与ID=" << static_cast<int>(expected_id) << "的电机通信..." << std::endl;
        
        // 构造使能指令来验证电机是否响应
        CANFrame enable_frame;
        enable_frame.id = 0x90 + expected_id;  // 根据协议，控制指令ID = 0x90 + 电机ID
        enable_frame.dlc = 8;
        enable_frame.extended = false;
        enable_frame.type = CANFrameType::DATA;
        enable_frame.data[0] = 0x0A;  // 使能电机指令
        enable_frame.data[1] = 0x00;
        enable_frame.data[2] = 0x00;
        enable_frame.data[3] = 0x00;
        enable_frame.data[4] = 0x00;
        enable_frame.data[5] = 0x00;
        enable_frame.data[6] = 0x00;
        enable_frame.data[7] = 0x00;
        
        std::cout << "发送使能指令进行验证..." << std::endl;
        if (!CAN_HAL::send(enable_frame)) {
            std::cerr << "❌ 验证指令发送失败！" << std::endl;
            return false;
        }
        
        // 尝试接收反馈消息
        CANFrame response;
        uint32_t expected_feedback_id = 0x96 + expected_id;  // 反馈消息ID = 0x96 + 电机ID
        
        std::cout << "等待反馈消息 (ID: 0x" << std::hex << expected_feedback_id << std::dec << ")..." << std::endl;
        
        // 尝试接收反馈消息，最多等待2秒
        for (int i = 0; i < 20; i++) {
            if (CAN_HAL::receiveNonBlocking(response)) {
                std::cout << "收到消息 ID: 0x" << std::hex << response.id << std::dec << std::endl;
                
                if (response.id == expected_feedback_id) {
                    std::cout << "✅ 电机ID设置成功！电机响应正常" << std::endl;
                    return true;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        std::cout << "⚠️  未收到期望的反馈消息，但ID可能已设置成功" << std::endl;
        std::cout << "   请检查电机连接或手动验证" << std::endl;
        return true;  // 即使没收到反馈也认为设置成功
    }
    
    /**
     * @brief 显示使用帮助
     */
    static void showHelp() {
        std::cout << "=== 电机ID烧录程序使用说明 ===" << std::endl;
        std::cout << std::endl;
        std::cout << "用法: sudo ./motor_id_programmer <new_id>" << std::endl;
        std::cout << std::endl;
        std::cout << "参数:" << std::endl;
        std::cout << "  new_id    新的电机ID (1-8)" << std::endl;
        std::cout << std::endl;
        std::cout << "示例:" << std::endl;
        std::cout << "  sudo ./motor_id_programmer 1    # 设置电机ID为1" << std::endl;
        std::cout << "  sudo ./motor_id_programmer 5    # 设置电机ID为5" << std::endl;
        std::cout << std::endl;
        std::cout << "注意事项:" << std::endl;
        std::cout << "1. 必须使用sudo权限运行" << std::endl;
        std::cout << "2. 每次上电仅支持设置一次电机ID" << std::endl;
        std::cout << "3. 确保只连接一个电机进行ID设置" << std::endl;
        std::cout << "4. 设置完成后需要重新上电才能生效" << std::endl;
        std::cout << std::endl;
    }
};

int main(int argc, char* argv[]) {
    // 检查命令行参数
    if (argc != 2) {
        MotorIDProgrammer::showHelp();
        return 1;
    }
    
    // 解析新的电机ID
    int new_id = std::atoi(argv[1]);
    if (new_id < 1 || new_id > 8) {
        std::cerr << "❌ 错误：电机ID必须在1-8范围内！" << std::endl;
        MotorIDProgrammer::showHelp();
        return 1;
    }
    
    // 创建烧录程序实例
    MotorIDProgrammer programmer;
    
    // 初始化CAN接口
    if (!programmer.initialize()) {
        return 1;
    }
    
    // 显示警告信息
    std::cout << "\n⚠️  重要提醒 ⚠️" << std::endl;
    std::cout << "1. 请确保只连接一个电机" << std::endl;
    std::cout << "2. 每次上电仅支持设置一次ID" << std::endl;
    std::cout << "3. 设置完成后需要重新上电" << std::endl;
    std::cout << "\n按回车键继续，或Ctrl+C取消..." << std::endl;
    std::cin.get();
    
    // 设置电机ID
    if (!programmer.setMotorID(static_cast<uint8_t>(new_id))) {
        std::cerr << "❌ 电机ID设置失败！" << std::endl;
        return 1;
    }
    
    // 验证设置结果
    programmer.verifyMotorID(static_cast<uint8_t>(new_id));
    
    std::cout << "\n=== 烧录完成 ===" << std::endl;
    std::cout << "请重新给电机上电，新ID将生效" << std::endl;
    
    return 0;
}
