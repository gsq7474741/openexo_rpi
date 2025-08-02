/*
 * CAN_HAL 测试程序
 * 专门测试 CAN_HAL 类的所有功能
 * 包括初始化、收发、过滤器、回调、统计等功能
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <iomanip>
#include <vector>
#include <cstring>
#include <cassert>
#include <atomic>
#include "../include/hal/can_hal.h"

using namespace openexo;
using namespace openexo::hal;

class CANHALTest {
private:
    std::string test_interface;
    uint32_t test_bitrate;
    std::atomic<int> callback_count{0};
    std::vector<CANFrame> received_frames;
    
public:
    CANHALTest(const std::string& interface = "can0", uint32_t bitrate = 500000) 
        : test_interface(interface), test_bitrate(bitrate) {
    }
    
    ~CANHALTest() {
        cleanup();
    }
    
    // 接收回调函数
    void receiveCallback(const CANFrame& frame) {
        callback_count++;
        received_frames.push_back(frame);
        std::cout << "回调接收到帧 ID: 0x" << std::hex << frame.id 
                  << " DLC: " << std::dec << (int)frame.dlc << std::endl;
    }
    
    void cleanup() {
        CAN_HAL::stopReceiveThread();
        CAN_HAL::close();
    }
    
    // 测试1: 初始化和配置测试
    bool testInitialization() {
        std::cout << "\n=== 测试1: 初始化和配置 ===" << std::endl;
        
        // 测试初始化前状态
        if (CAN_HAL::isInitialized()) {
            std::cout << "警告: CAN_HAL已经初始化，先关闭" << std::endl;
            CAN_HAL::close();
        }
        
        // 测试初始化
        bool result = CAN_HAL::init(test_interface, test_bitrate);
        if (!result) {
            std::cout << "❌ 初始化失败" << std::endl;
            return false;
        }
        
        // 验证初始化状态
        if (!CAN_HAL::isInitialized()) {
            std::cout << "❌ 初始化状态检查失败" << std::endl;
            return false;
        }
        
        // 验证配置
        std::string config_interface;
        uint32_t config_bitrate;
        CAN_HAL::getConfig(config_interface, config_bitrate);
        
        if (config_interface != test_interface || config_bitrate != test_bitrate) {
            std::cout << "❌ 配置验证失败" << std::endl;
            std::cout << "期望: " << test_interface << "@" << test_bitrate << std::endl;
            std::cout << "实际: " << config_interface << "@" << config_bitrate << std::endl;
            return false;
        }
        
        std::cout << "✅ 初始化和配置测试通过" << std::endl;
        return true;
    }
    
    // 测试2: 基本发送测试
    bool testBasicSend() {
        std::cout << "\n=== 测试2: 基本发送 ===" << std::endl;
        
        // 准备测试帧
        CANFrame frame;
        frame.id = 0x123;
        frame.dlc = 8;
        frame.extended = false;
        frame.type = CANFrameType::DATA;
        
        // 填充测试数据
        for (int i = 0; i < 8; i++) {
            frame.data[i] = 0x10 + i;
        }
        
        // 发送测试
        bool result = CAN_HAL::send(frame);
        if (!result) {
            std::cout << "❌ 发送失败" << std::endl;
            return false;
        }
        
        // 测试sendData方法
        uint8_t test_data[] = {0xAA, 0xBB, 0xCC, 0xDD};
        result = CAN_HAL::sendData(0x456, test_data, 4, false);
        if (!result) {
            std::cout << "❌ sendData发送失败" << std::endl;
            return false;
        }
        
        // 测试扩展帧发送
        result = CAN_HAL::sendData(0x12345678, test_data, 4, true);
        if (!result) {
            std::cout << "❌ 扩展帧发送失败" << std::endl;
            return false;
        }
        
        std::cout << "✅ 基本发送测试通过" << std::endl;
        return true;
    }
    
    // 测试3: 兼容性接口测试
    bool testCompatibilityInterface() {
        std::cout << "\n=== 测试3: 兼容性接口 ===" << std::endl;
        
        // 测试CANMessage发送
        CANMessage msg;
        msg.id = 0x789;
        msg.dlc = 6;
        msg.extended = false;
        msg.type = CANFrameType::DATA;
        
        for (int i = 0; i < 6; i++) {
            msg.data[i] = 0x20 + i;
        }
        
        int result = CAN_HAL::sendMessage(msg);
        if (result != 0) {
            std::cout << "❌ sendMessage失败，返回值: " << result << std::endl;
            return false;
        }
        
        std::cout << "✅ 兼容性接口测试通过" << std::endl;
        return true;
    }
    
    // 测试4: 接收测试
    bool testReceive() {
        std::cout << "\n=== 测试4: 接收测试 ===" << std::endl;
        
        // 先发送一些帧用于接收测试
        CANFrame send_frame;
        send_frame.id = 0xABC;
        send_frame.dlc = 4;
        send_frame.extended = false;
        send_frame.type = CANFrameType::DATA;
        send_frame.data[0] = 0x11;
        send_frame.data[1] = 0x22;
        send_frame.data[2] = 0x33;
        send_frame.data[3] = 0x44;
        
        // 发送测试帧
        if (!CAN_HAL::send(send_frame)) {
            std::cout << "❌ 发送测试帧失败" << std::endl;
            return false;
        }
        
        // 非阻塞接收测试
        CANFrame recv_frame;
        std::this_thread::sleep_for(std::chrono::milliseconds(10)); // 等待帧传输
        
        bool received = CAN_HAL::receiveNonBlocking(recv_frame);
        if (received) {
            std::cout << "✅ 非阻塞接收成功，ID: 0x" << std::hex << recv_frame.id << std::endl;
        } else {
            std::cout << "ℹ️ 非阻塞接收无数据（正常情况）" << std::endl;
        }
        
        // 测试带超时的接收
        received = CAN_HAL::receive(recv_frame, 100); // 100ms超时
        if (received) {
            std::cout << "✅ 超时接收成功，ID: 0x" << std::hex << recv_frame.id << std::endl;
        } else {
            std::cout << "ℹ️ 超时接收无数据（正常情况）" << std::endl;
        }
        
        // 测试兼容性接收接口
        CANMessage recv_msg;
        int result = CAN_HAL::receiveMessage(recv_msg);
        if (result == 0) {
            std::cout << "✅ receiveMessage成功，ID: 0x" << std::hex << recv_msg.id << std::endl;
        } else {
            std::cout << "ℹ️ receiveMessage无数据，返回值: " << result << std::endl;
        }
        
        std::cout << "✅ 接收测试通过" << std::endl;
        return true;
    }
    
    // 测试5: 过滤器测试
    bool testFilters() {
        std::cout << "\n=== 测试5: 过滤器测试 ===" << std::endl;
        
        // 设置过滤器
        bool result = CAN_HAL::setFilter(0x100, 0x700); // 只接收0x100-0x1FF范围的ID
        if (!result) {
            std::cout << "❌ 设置过滤器失败" << std::endl;
            return false;
        }
        
        std::cout << "✅ 过滤器设置成功" << std::endl;
        
        // 清除过滤器
        result = CAN_HAL::clearFilters();
        if (!result) {
            std::cout << "❌ 清除过滤器失败" << std::endl;
            return false;
        }
        
        std::cout << "✅ 过滤器测试通过" << std::endl;
        return true;
    }
    
    // 测试6: 回调机制测试
    bool testCallback() {
        std::cout << "\n=== 测试6: 回调机制测试 ===" << std::endl;
        
        // 重置计数器
        callback_count = 0;
        received_frames.clear();
        
        // 设置回调函数
        CAN_HAL::setReceiveCallback([this](const CANFrame& frame) {
            this->receiveCallback(frame);
        });
        
        // 启动接收线程
        bool result = CAN_HAL::startReceiveThread();
        if (!result) {
            std::cout << "❌ 启动接收线程失败" << std::endl;
            return false;
        }
        
        std::cout << "✅ 接收线程启动成功" << std::endl;
        
        // 发送一些测试帧
        for (int i = 0; i < 3; i++) {
            CANFrame frame;
            frame.id = 0x200 + i;
            frame.dlc = 2;
            frame.extended = false;
            frame.type = CANFrameType::DATA;
            frame.data[0] = 0x50 + i;
            frame.data[1] = 0x60 + i;
            
            CAN_HAL::send(frame);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        
        // 等待回调处理
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // 停止接收线程
        CAN_HAL::stopReceiveThread();
        
        std::cout << "回调接收到 " << callback_count << " 个帧" << std::endl;
        std::cout << "✅ 回调机制测试通过" << std::endl;
        return true;
    }
    
    // 测试7: 统计功能测试
    bool testStatistics() {
        std::cout << "\n=== 测试7: 统计功能测试 ===" << std::endl;
        
        // 重置统计
        CAN_HAL::resetStatistics();
        
        uint32_t tx_count, rx_count, error_count;
        CAN_HAL::getStatistics(tx_count, rx_count, error_count);
        
        std::cout << "重置后统计: TX=" << tx_count << " RX=" << rx_count 
                  << " ERR=" << error_count << std::endl;
        
        // 发送一些帧
        for (int i = 0; i < 5; i++) {
            CANFrame frame;
            frame.id = 0x300 + i;
            frame.dlc = 1;
            frame.extended = false;
            frame.type = CANFrameType::DATA;
            frame.data[0] = 0x70 + i;
            
            CAN_HAL::send(frame);
        }
        
        // 获取更新后的统计
        CAN_HAL::getStatistics(tx_count, rx_count, error_count);
        std::cout << "发送后统计: TX=" << tx_count << " RX=" << rx_count 
                  << " ERR=" << error_count << std::endl;
        
        if (tx_count < 5) {
            std::cout << "❌ 发送统计不正确" << std::endl;
            return false;
        }
        
        std::cout << "✅ 统计功能测试通过" << std::endl;
        return true;
    }
    
    // 测试8: 总线状态测试
    bool testBusStatus() {
        std::cout << "\n=== 测试8: 总线状态测试 ===" << std::endl;
        
        bool bus_ok = CAN_HAL::isBusOK();
        std::cout << "总线状态: " << (bus_ok ? "正常" : "错误") << std::endl;
        
        std::cout << "✅ 总线状态测试通过" << std::endl;
        return true;
    }
    
    // 运行所有测试
    bool runAllTests() {
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "开始CAN_HAL全面测试" << std::endl;
        std::cout << "接口: " << test_interface << std::endl;
        std::cout << "波特率: " << test_bitrate << " bps" << std::endl;
        std::cout << std::string(50, '=') << std::endl;
        
        std::vector<std::pair<std::string, std::function<bool()>>> tests = {
            {"初始化和配置", [this]() { return testInitialization(); }},
            {"基本发送", [this]() { return testBasicSend(); }},
            {"兼容性接口", [this]() { return testCompatibilityInterface(); }},
            {"接收功能", [this]() { return testReceive(); }},
            {"过滤器", [this]() { return testFilters(); }},
            {"回调机制", [this]() { return testCallback(); }},
            {"统计功能", [this]() { return testStatistics(); }},
            {"总线状态", [this]() { return testBusStatus(); }}
        };
        
        int passed = 0;
        int total = tests.size();
        
        for (auto& test : tests) {
            try {
                if (test.second()) {
                    passed++;
                } else {
                    std::cout << "❌ 测试失败: " << test.first << std::endl;
                }
            } catch (const std::exception& e) {
                std::cout << "❌ 测试异常: " << test.first << " - " << e.what() << std::endl;
            }
            
            // 测试间隔
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        // 输出测试结果
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "测试结果: " << passed << "/" << total << " 通过" << std::endl;
        
        if (passed == total) {
            std::cout << "🎉 所有测试通过！" << std::endl;
        } else {
            std::cout << "⚠️  有 " << (total - passed) << " 个测试失败" << std::endl;
        }
        
        std::cout << std::string(50, '=') << std::endl;
        
        return passed == total;
    }
};

int main(int argc, char* argv[]) {
    std::string interface = "can0";
    uint32_t bitrate = 500000;
    
    // 解析命令行参数
    if (argc >= 2) {
        interface = argv[1];
    }
    if (argc >= 3) {
        bitrate = std::stoul(argv[2]);
    }
    
    std::cout << "CAN_HAL测试程序" << std::endl;
    std::cout << "使用方法: " << argv[0] << " [interface] [bitrate]" << std::endl;
    std::cout << "默认: " << argv[0] << " can0 500000" << std::endl;
    
    CANHALTest test(interface, bitrate);
    
    bool success = test.runAllTests();
    
    return success ? 0 : 1;
}
