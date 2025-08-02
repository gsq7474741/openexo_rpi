/*
 * CAN总线监听诊断工具
 * 用于调试电机反馈问题
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <iomanip>
#include "../include/hal/can_hal.h"
#include "../include/common/types.h"

using namespace openexo;
using namespace openexo::hal;

class CANListener {
private:
    CAN_HAL* can_hal;
    bool listening;
    
public:
    CANListener() : listening(false) {
        can_hal = new CAN_HAL();
    }
    
    ~CANListener() {
        if (can_hal) {
            can_hal->close();
            delete can_hal;
        }
    }
    
    bool initialize() {
        std::cout << "=== CAN总线监听诊断工具 ===" << std::endl;
        std::cout << "用于诊断电机反馈问题" << std::endl;
        std::cout << "期望接收ID: 0x97 (电机1反馈)" << std::endl;
        std::cout << std::endl;
        
        if (!can_hal->init("can0", 500000)) {
            std::cerr << "CAN接口初始化失败！" << std::endl;
            return false;
        }
        
        std::cout << "CAN接口初始化成功" << std::endl;
        return true;
    }
    
    void startListening(int duration_seconds = 10) {
        listening = true;
        auto start_time = std::chrono::steady_clock::now();
        
        std::cout << "\n=== 开始监听CAN总线 ===" << std::endl;
        std::cout << "监听时长: " << duration_seconds << "秒" << std::endl;
        std::cout << "时间戳    | ID     | DLC | 数据" << std::endl;
        std::cout << "----------|--------|-----|------------------" << std::endl;
        
        int message_count = 0;
        
        while (listening) {
            auto current_time = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                current_time - start_time).count();
            
            if (elapsed >= duration_seconds) {
                break;
            }
            
            // 尝试接收CAN消息
            CANMessage msg;
            if (CAN_HAL::receiveMessage(msg) == 0) { // 使用静态方法
                message_count++;
                
                // 计算时间戳
                auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    current_time - start_time).count();
                
                // 格式化输出
                std::cout << std::setw(8) << elapsed_ms << "ms | "
                          << "0x" << std::hex << std::setw(4) << std::setfill('0') 
                          << msg.id << std::dec << " | "
                          << std::setw(3) << static_cast<int>(msg.dlc) << " | ";
                
                // 输出数据
                for (int i = 0; i < msg.dlc; i++) {
                    std::cout << std::hex << std::setw(2) << std::setfill('0') 
                              << static_cast<int>(msg.data[i]) << " ";
                }
                std::cout << std::dec << std::endl;
                
                // 特别标记电机反馈消息
                if (msg.id == 0x97) {
                    std::cout << "         *** 这是电机1的反馈消息！***" << std::endl;
                }
            }
            
            // 短暂休眠避免CPU占用过高
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        
        std::cout << "\n=== 监听结束 ===" << std::endl;
        std::cout << "总共接收到 " << message_count << " 条CAN消息" << std::endl;
        
        if (message_count == 0) {
            std::cout << "\n⚠️  警告：没有接收到任何CAN消息！" << std::endl;
            std::cout << "可能的原因：" << std::endl;
            std::cout << "1. 电机未上电或未连接" << std::endl;
            std::cout << "2. CAN总线配置问题" << std::endl;
            std::cout << "3. 电机ID不是1，或者协议不匹配" << std::endl;
            std::cout << "4. 电机需要先发送命令才会反馈" << std::endl;
        }
    }
    
    void stop() {
        listening = false;
    }
};

void printUsage(const char* program_name) {
    std::cout << "用法: " << program_name << " [监听时长(秒)]" << std::endl;
    std::cout << "默认监听10秒" << std::endl;
    std::cout << "示例: " << program_name << " 15" << std::endl;
}

int main(int argc, char* argv[]) {
    int duration = 10; // 默认10秒
    
    if (argc > 1) {
        if (std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help") {
            printUsage(argv[0]);
            return 0;
        }
        
        duration = std::atoi(argv[1]);
        if (duration <= 0) {
            std::cerr << "错误：无效的监听时长 " << duration << std::endl;
            return -1;
        }
    }
    
    CANListener listener;
    
    if (!listener.initialize()) {
        std::cerr << "初始化失败！" << std::endl;
        return -1;
    }
    
    try {
        listener.startListening(duration);
    } catch (const std::exception& e) {
        std::cerr << "监听过程中发生异常: " << e.what() << std::endl;
        return -1;
    }
    
    std::cout << "CAN监听程序正常结束" << std::endl;
    return 0;
}
