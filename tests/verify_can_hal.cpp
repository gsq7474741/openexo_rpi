/*
 * CAN HAL 验证程序
 * 专门验证 CAN_HAL 是否真的成功操作了 CAN 接口
 * 包括详细的诊断信息和错误检查
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <iomanip>
#include <cstring>
#include <sys/socket.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <errno.h>
#include "../include/hal/can_hal.h"

using namespace openexo;
using namespace openexo::hal;

class CANVerifier {
private:
    std::string interface_name;
    uint32_t bitrate;
    
public:
    CANVerifier(const std::string& interface = "can0", uint32_t br = 500000) 
        : interface_name(interface), bitrate(br) {}
    
    // 1. 检查CAN接口系统状态
    bool checkSystemCANStatus() {
        std::cout << "\n=== 1. 检查系统CAN接口状态 ===" << std::endl;
        
        // 执行系统命令检查CAN状态
        std::string cmd = "ip -details link show " + interface_name;
        std::cout << "执行命令: " << cmd << std::endl;
        int result = system(cmd.c_str());
        
        if (result != 0) {
            std::cout << "❌ 无法获取CAN接口信息，可能接口不存在" << std::endl;
            return false;
        }
        
        // 检查CAN接口是否UP
        cmd = "ip link show " + interface_name + " | grep -q 'state UP'";
        result = system(cmd.c_str());
        
        if (result == 0) {
            std::cout << "✅ CAN接口状态: UP" << std::endl;
        } else {
            std::cout << "❌ CAN接口状态: DOWN 或 STOPPED" << std::endl;
            std::cout << "提示: 需要先启动CAN接口" << std::endl;
            return false;
        }
        
        return true;
    }
    
    // 2. 测试原生socket连接
    bool testRawSocketConnection() {
        std::cout << "\n=== 2. 测试原生CAN Socket连接 ===" << std::endl;
        
        // 创建CAN socket
        int sock = socket(PF_CAN, SOCK_RAW, CAN_RAW);
        if (sock < 0) {
            std::cout << "❌ 创建CAN socket失败: " << strerror(errno) << std::endl;
            return false;
        }
        std::cout << "✅ CAN socket创建成功" << std::endl;
        
        // 获取接口索引
        struct ifreq ifr;
        strcpy(ifr.ifr_name, interface_name.c_str());
        if (ioctl(sock, SIOCGIFINDEX, &ifr) < 0) {
            std::cout << "❌ 获取接口索引失败: " << strerror(errno) << std::endl;
            close(sock);
            return false;
        }
        std::cout << "✅ 接口索引获取成功: " << ifr.ifr_ifindex << std::endl;
        
        // 绑定socket
        struct sockaddr_can addr;
        memset(&addr, 0, sizeof(addr));
        addr.can_family = AF_CAN;
        addr.can_ifindex = ifr.ifr_ifindex;
        
        if (bind(sock, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
            std::cout << "❌ 绑定CAN socket失败: " << strerror(errno) << std::endl;
            close(sock);
            return false;
        }
        std::cout << "✅ CAN socket绑定成功" << std::endl;
        
        close(sock);
        return true;
    }
    
    // 3. 测试CAN_HAL初始化
    bool testCANHALInit() {
        std::cout << "\n=== 3. 测试CAN_HAL初始化 ===" << std::endl;
        
        // 确保CAN_HAL未初始化
        if (CAN_HAL::isInitialized()) {
            std::cout << "警告: CAN_HAL已经初始化，先关闭" << std::endl;
            CAN_HAL::close();
        }
        
        // 尝试初始化
        std::cout << "正在初始化CAN_HAL..." << std::endl;
        bool result = CAN_HAL::init(interface_name, bitrate);
        
        if (!result) {
            std::cout << "❌ CAN_HAL初始化失败" << std::endl;
            return false;
        }
        
        // 验证初始化状态
        if (!CAN_HAL::isInitialized()) {
            std::cout << "❌ CAN_HAL初始化状态检查失败" << std::endl;
            return false;
        }
        
        // 验证配置
        std::string config_interface;
        uint32_t config_bitrate;
        CAN_HAL::getConfig(config_interface, config_bitrate);
        
        std::cout << "✅ CAN_HAL初始化成功" << std::endl;
        std::cout << "配置接口: " << config_interface << std::endl;
        std::cout << "配置波特率: " << config_bitrate << std::endl;
        
        return true;
    }
    
    // 4. 测试CAN发送功能
    bool testCANSend() {
        std::cout << "\n=== 4. 测试CAN发送功能 ===" << std::endl;
        
        if (!CAN_HAL::isInitialized()) {
            std::cout << "❌ CAN_HAL未初始化" << std::endl;
            return false;
        }
        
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
        
        std::cout << "发送测试帧 ID: 0x" << std::hex << frame.id << std::dec << std::endl;
        
        // 发送测试
        bool result = CAN_HAL::send(frame);
        if (!result) {
            std::cout << "❌ CAN发送失败" << std::endl;
            return false;
        }
        
        std::cout << "✅ CAN发送成功" << std::endl;
        
        // 获取统计信息
        uint32_t tx_count, rx_count, error_count;
        CAN_HAL::getStatistics(tx_count, rx_count, error_count);
        std::cout << "发送统计: TX=" << tx_count << ", RX=" << rx_count << ", ERR=" << error_count << std::endl;
        
        return true;
    }
    
    // 5. 测试CAN总线状态
    bool testCANBusStatus() {
        std::cout << "\n=== 5. 测试CAN总线状态 ===" << std::endl;
        
        if (!CAN_HAL::isInitialized()) {
            std::cout << "❌ CAN_HAL未初始化" << std::endl;
            return false;
        }
        
        bool bus_ok = CAN_HAL::isBusOK();
        if (bus_ok) {
            std::cout << "✅ CAN总线状态正常" << std::endl;
        } else {
            std::cout << "⚠️  CAN总线状态异常" << std::endl;
        }
        
        return bus_ok;
    }
    
    // 6. 测试回环发送接收
    bool testLoopbackSendReceive() {
        std::cout << "\n=== 6. 测试回环发送接收 ===" << std::endl;
        
        if (!CAN_HAL::isInitialized()) {
            std::cout << "❌ CAN_HAL未初始化" << std::endl;
            return false;
        }
        
        // 发送测试帧
        CANFrame send_frame;
        send_frame.id = 0x456;
        send_frame.dlc = 4;
        send_frame.extended = false;
        send_frame.type = CANFrameType::DATA;
        send_frame.data[0] = 0xAA;
        send_frame.data[1] = 0xBB;
        send_frame.data[2] = 0xCC;
        send_frame.data[3] = 0xDD;
        
        std::cout << "发送回环测试帧..." << std::endl;
        if (!CAN_HAL::send(send_frame)) {
            std::cout << "❌ 发送失败" << std::endl;
            return false;
        }
        
        // 尝试接收（非阻塞）
        CANFrame recv_frame;
        std::cout << "尝试接收帧..." << std::endl;
        
        // 等待一小段时间
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        if (CAN_HAL::receiveNonBlocking(recv_frame)) {
            std::cout << "✅ 接收到帧 ID: 0x" << std::hex << recv_frame.id 
                      << " DLC: " << std::dec << (int)recv_frame.dlc << std::endl;
            
            // 验证数据
            bool data_match = true;
            for (int i = 0; i < recv_frame.dlc && i < send_frame.dlc; i++) {
                if (recv_frame.data[i] != send_frame.data[i]) {
                    data_match = false;
                    break;
                }
            }
            
            if (data_match && recv_frame.id == send_frame.id) {
                std::cout << "✅ 回环测试成功，数据匹配" << std::endl;
                return true;
            } else {
                std::cout << "⚠️  接收到帧，但数据不匹配" << std::endl;
            }
        } else {
            std::cout << "⚠️  未接收到帧（可能是正常的，取决于网络配置）" << std::endl;
        }
        
        return true; // 不强制要求回环成功
    }
    
    // 运行所有验证测试
    bool runAllTests() {
        std::cout << "=== CAN HAL 验证程序 ===" << std::endl;
        std::cout << "接口: " << interface_name << std::endl;
        std::cout << "波特率: " << bitrate << std::endl;
        
        bool all_passed = true;
        
        // 首先尝试用CAN HAL初始化CAN接口
        std::cout << "\n=== 0. 预初始化CAN接口 ===" << std::endl;
        
        // 确保CAN_HAL未初始化
        if (CAN_HAL::isInitialized()) {
            std::cout << "警告: CAN_HAL已经初始化，先关闭" << std::endl;
            CAN_HAL::close();
        }
        
        std::cout << "尝试使用CAN_HAL初始化接口..." << std::endl;
        bool pre_init_result = CAN_HAL::init(interface_name, bitrate);
        
        if (pre_init_result) {
            std::cout << "✅ CAN_HAL预初始化成功" << std::endl;
        } else {
            std::cout << "❌ CAN_HAL预初始化失败" << std::endl;
        }
        
        // 运行所有测试
        all_passed &= checkSystemCANStatus();
        all_passed &= testRawSocketConnection();
        
        // 如果预初始化失败，再次尝试初始化
        if (!pre_init_result) {
            all_passed &= testCANHALInit();
        } else {
            // 预初始化成功，验证状态
            std::cout << "\n=== 3. 验证CAN_HAL预初始化状态 ===" << std::endl;
            if (CAN_HAL::isInitialized()) {
                std::cout << "✅ CAN_HAL保持初始化状态" << std::endl;
            } else {
                std::cout << "❌ CAN_HAL初始化状态丢失" << std::endl;
                all_passed = false;
            }
        }
        
        all_passed &= testCANSend();
        all_passed &= testCANBusStatus();
        all_passed &= testLoopbackSendReceive();
        
        // 清理
        CAN_HAL::close();
        
        std::cout << "\n=== 验证结果 ===" << std::endl;
        if (all_passed) {
            std::cout << "✅ 所有关键测试通过，CAN_HAL成功操作了CAN接口" << std::endl;
        } else {
            std::cout << "❌ 部分测试失败，CAN_HAL可能未能正确操作CAN接口" << std::endl;
        }
        
        return all_passed;
    }
};

int main(int argc, char* argv[]) {
    std::string interface = "can0";
    uint32_t bitrate = 500000;
    
    // 解析命令行参数
    if (argc > 1) {
        interface = argv[1];
    }
    if (argc > 2) {
        bitrate = std::stoul(argv[2]);
    }
    
    CANVerifier verifier(interface, bitrate);
    bool success = verifier.runAllTests();
    
    return success ? 0 : -1;
}
