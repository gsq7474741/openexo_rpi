/*
 * CAN总线测试程序 - 树莓派版本
 * 测试CAN HAL的基本功能，包括初始化、发送、接收和错误处理
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <iomanip>
#include <vector>
#include <cstring>
#include "../include/hal/can_hal.h"
#include "../include/hal/gpio_hal.h"
#include "../include/common/types.h"

using namespace openexo;
using namespace openexo::hal;

class CANTest {
private:
    std::string can_interface;
    uint32_t can_bitrate;
    bool test_running;
    
    // 测试统计
    uint32_t frames_sent;
    uint32_t frames_received;
    uint32_t send_errors;
    uint32_t receive_errors;
    
public:
    CANTest(const std::string& interface = "can0", uint32_t bitrate = 500000) 
        : can_interface(interface), can_bitrate(bitrate), test_running(false),
          frames_sent(0), frames_received(0), send_errors(0), receive_errors(0) {
    }
    
    ~CANTest() {
        cleanup();
    }
    
    bool initialize() {
        std::cout << "=== CAN总线测试程序 ===" << std::endl;
        std::cout << "接口: " << can_interface << std::endl;
        std::cout << "波特率: " << can_bitrate << " bps" << std::endl;
        std::cout << "========================" << std::endl;
        
        // 初始化GPIO
        if (!GPIO_HAL::init()) {
            std::cerr << "错误: GPIO初始化失败" << std::endl;
            return false;
        }
        
        // 初始化CAN总线
        if (!CAN_HAL::init(can_interface, can_bitrate)) {
            std::cerr << "错误: CAN总线初始化失败" << std::endl;
            return false;
        }
        
        std::cout << "CAN总线初始化成功" << std::endl;
        test_running = true;
        return true;
    }
    
    void cleanup() {
        if (test_running) {
            CAN_HAL::close();
            test_running = false;
            std::cout << "CAN总线已关闭" << std::endl;
        }
    }
    
    // 测试1: 基本发送功能
    bool testBasicSend() {
        std::cout << "\n--- 测试1: 基本发送功能 ---" << std::endl;
        
        // 准备测试数据
        uint8_t test_data[] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
        uint32_t test_id = 0x123;
        
        // 发送标准帧
        if (CAN_HAL::sendData(test_id, test_data, 8, false)) {
            frames_sent++;
            std::cout << "✓ 标准帧发送成功 (ID: 0x" << std::hex << test_id << std::dec << ")" << std::endl;
        } else {
            send_errors++;
            std::cout << "✗ 标准帧发送失败" << std::endl;
            return false;
        }
        
        // 发送扩展帧
        uint32_t ext_id = 0x12345678;
        if (CAN_HAL::sendData(ext_id, test_data, 8, true)) {
            frames_sent++;
            std::cout << "✓ 扩展帧发送成功 (ID: 0x" << std::hex << ext_id << std::dec << ")" << std::endl;
        } else {
            send_errors++;
            std::cout << "✗ 扩展帧发送失败" << std::endl;
            return false;
        }
        
        return true;
    }
    
    // 测试2: 结构体发送功能
    bool testStructSend() {
        std::cout << "\n--- 测试2: 结构体发送功能 ---" << std::endl;
        
        CANFrame frame;
        frame.id = 0x456;
        frame.dlc = 6;
        frame.extended = false;
        frame.type = CANFrameType::DATA;
        
        // 填充测试数据
        for (int i = 0; i < frame.dlc; i++) {
            frame.data[i] = 0xA0 + i;
        }
        
        if (CAN_HAL::send(frame)) {
            frames_sent++;
            std::cout << "✓ 结构体帧发送成功 (ID: 0x" << std::hex << frame.id << std::dec 
                      << ", DLC: " << (int)frame.dlc << ")" << std::endl;
            return true;
        } else {
            send_errors++;
            std::cout << "✗ 结构体帧发送失败" << std::endl;
            return false;
        }
    }
    
    // 测试3: 接收功能（非阻塞）
    bool testReceive() {
        std::cout << "\n--- 测试3: 接收功能测试 ---" << std::endl;
        std::cout << "等待接收CAN帧... (10秒超时)" << std::endl;
        
        CANFrame received_frame;
        auto start_time = std::chrono::steady_clock::now();
        auto timeout = std::chrono::seconds(10);
        
        while (std::chrono::steady_clock::now() - start_time < timeout) {
            if (CAN_HAL::receiveNonBlocking(received_frame)) {
                frames_received++;
                std::cout << "✓ 接收到CAN帧:" << std::endl;
                std::cout << "  ID: 0x" << std::hex << received_frame.id << std::dec;
                std::cout << (received_frame.extended ? " (扩展帧)" : " (标准帧)") << std::endl;
                std::cout << "  DLC: " << (int)received_frame.dlc << std::endl;
                std::cout << "  数据: ";
                for (int i = 0; i < received_frame.dlc; i++) {
                    std::cout << "0x" << std::hex << std::setfill('0') << std::setw(2) 
                              << (int)received_frame.data[i] << " ";
                }
                std::cout << std::dec << std::endl;
                return true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        std::cout << "⚠ 未接收到CAN帧 (可能没有其他设备发送)" << std::endl;
        return true; // 这不算错误，只是没有数据
    }
    
    // 测试4: 阻塞接收功能
    bool testBlockingReceive() {
        std::cout << "\n--- 测试4: 阻塞接收测试 ---" << std::endl;
        std::cout << "阻塞等待CAN帧... (5秒超时)" << std::endl;
        
        CANFrame received_frame;
        if (CAN_HAL::receive(received_frame, 5000)) {
            frames_received++;
            std::cout << "✓ 阻塞接收成功:" << std::endl;
            std::cout << "  ID: 0x" << std::hex << received_frame.id << std::dec;
            std::cout << (received_frame.extended ? " (扩展帧)" : " (标准帧)") << std::endl;
            std::cout << "  DLC: " << (int)received_frame.dlc << std::endl;
            return true;
        } else {
            std::cout << "⚠ 阻塞接收超时 (可能没有其他设备发送)" << std::endl;
            return true; // 这不算错误，只是超时
        }
    }
    
    // 测试5: 兼容性接口测试
    bool testCompatibilityInterface() {
        std::cout << "\n--- 测试5: 兼容性接口测试 ---" << std::endl;
        
        CANMessage msg;
        msg.id = 0x789;
        msg.dlc = 4;
        msg.extended = false;
        msg.type = CANFrameType::DATA;
        msg.data[0] = 0xDE;
        msg.data[1] = 0xAD;
        msg.data[2] = 0xBE;
        msg.data[3] = 0xEF;
        
        if (CAN_HAL::sendMessage(msg) == 0) {
            frames_sent++;
            std::cout << "✓ 兼容性发送接口测试成功" << std::endl;
        } else {
            send_errors++;
            std::cout << "✗ 兼容性发送接口测试失败" << std::endl;
            return false;
        }
        
        // 测试接收接口
        CANMessage recv_msg;
        int result = CAN_HAL::receiveMessage(recv_msg);
        if (result == 0) {
            frames_received++;
            std::cout << "✓ 兼容性接收接口测试成功" << std::endl;
        } else {
            std::cout << "⚠ 兼容性接收接口无数据 (正常)" << std::endl;
        }
        
        return true;
    }
    
    // 测试6: 压力测试
    bool testStressTest() {
        std::cout << "\n--- 测试6: 压力测试 ---" << std::endl;
        std::cout << "发送100个CAN帧..." << std::endl;
        
        uint32_t success_count = 0;
        uint32_t total_frames = 100;
        
        auto start_time = std::chrono::steady_clock::now();
        
        for (uint32_t i = 0; i < total_frames; i++) {
            uint8_t data[8];
            for (int j = 0; j < 8; j++) {
                data[j] = (i + j) & 0xFF;
            }
            
            if (CAN_HAL::sendData(0x100 + i, data, 8, false)) {
                success_count++;
                frames_sent++;
            } else {
                send_errors++;
            }
            
            // 小延时避免总线拥塞
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
        
        auto end_time = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        
        std::cout << "压力测试结果:" << std::endl;
        std::cout << "  发送帧数: " << success_count << "/" << total_frames << std::endl;
        std::cout << "  成功率: " << (success_count * 100.0 / total_frames) << "%" << std::endl;
        std::cout << "  耗时: " << duration.count() << " ms" << std::endl;
        std::cout << "  平均速率: " << (success_count * 1000.0 / duration.count()) << " 帧/秒" << std::endl;
        
        return success_count > (total_frames * 0.95); // 95%成功率算通过
    }
    
    void runAllTests() {
        if (!initialize()) {
            return;
        }
        
        std::cout << "\n开始CAN总线测试..." << std::endl;
        
        bool all_passed = true;
        
        all_passed &= testBasicSend();
        all_passed &= testStructSend();
        all_passed &= testReceive();
        all_passed &= testBlockingReceive();
        all_passed &= testCompatibilityInterface();
        all_passed &= testStressTest();
        
        // 打印测试统计
        std::cout << "\n=== 测试统计 ===" << std::endl;
        std::cout << "发送帧数: " << frames_sent << std::endl;
        std::cout << "接收帧数: " << frames_received << std::endl;
        std::cout << "发送错误: " << send_errors << std::endl;
        std::cout << "接收错误: " << receive_errors << std::endl;
        
        if (all_passed && send_errors == 0) {
            std::cout << "\n✓ 所有CAN测试通过!" << std::endl;
        } else {
            std::cout << "\n✗ 部分CAN测试失败!" << std::endl;
        }
        
        cleanup();
    }
    
    void printUsage() {
        std::cout << "用法: ./test_can [选项]" << std::endl;
        std::cout << "选项:" << std::endl;
        std::cout << "  -i <接口>    指定CAN接口 (默认: can0)" << std::endl;
        std::cout << "  -b <波特率>  指定波特率 (默认: 500000)" << std::endl;
        std::cout << "  -h           显示帮助信息" << std::endl;
        std::cout << std::endl;
        std::cout << "注意: 运行前请确保CAN接口已配置:" << std::endl;
        std::cout << "  sudo ip link set can0 type can bitrate 500000" << std::endl;
        std::cout << "  sudo ip link set up can0" << std::endl;
    }
};

int main(int argc, char* argv[]) {
    std::string interface = "can0";
    uint32_t bitrate = 500000;
    
    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-i") == 0 && i + 1 < argc) {
            interface = argv[++i];
        } else if (strcmp(argv[i], "-b") == 0 && i + 1 < argc) {
            bitrate = std::stoul(argv[++i]);
        } else if (strcmp(argv[i], "-h") == 0) {
            CANTest test;
            test.printUsage();
            return 0;
        }
    }
    
    std::cout << "OpenExo CAN测试程序" << std::endl;
    std::cout << "注意: 此程序需要sudo权限运行" << std::endl;
    std::cout << "按Ctrl+C退出" << std::endl;
    
    CANTest test(interface, bitrate);
    test.runAllTests();
    
    return 0;
}
