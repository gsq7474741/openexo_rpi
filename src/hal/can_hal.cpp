#include "hal/can_hal.h"
#include <linux/can.h>
#include <linux/can/raw.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <thread>
#include <poll.h>

namespace openexo {
namespace hal {

int CAN_HAL::can_socket_ = -1;
std::string CAN_HAL::interface_ = "can0";
uint32_t CAN_HAL::bitrate_ = 500000;
bool CAN_HAL::initialized_ = false;
bool CAN_HAL::receive_thread_running_ = false;
CANReceiveCallback CAN_HAL::receive_callback_ = nullptr;
uint32_t CAN_HAL::tx_count_ = 0;
uint32_t CAN_HAL::rx_count_ = 0;
uint32_t CAN_HAL::error_count_ = 0;

bool CAN_HAL::configureInterface(const std::string& interface, uint32_t bitrate) {
    // 配置CAN接口的波特率
    std::string cmd = "sudo ip link set " + interface + " type can bitrate " + std::to_string(bitrate);
    int result = system(cmd.c_str());
    if (result != 0) {
        std::cerr << "Failed to configure CAN interface bitrate" << std::endl;
        return false;
    }
    
    // 启动CAN接口
    cmd = "sudo ip link set " + interface + " up";
    result = system(cmd.c_str());
    if (result != 0) {
        std::cerr << "Failed to bring up CAN interface" << std::endl;
        return false;
    }
    
    return true;
}

bool CAN_HAL::init(const std::string& interface, uint32_t bitrate) {
    if (initialized_) {
        return true;
    }
    
    interface_ = interface;
    bitrate_ = bitrate;
    
    // 配置CAN接口
    if (!configureInterface(interface, bitrate)) {
        return false;
    }
    
    // 创建CAN socket
    can_socket_ = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (can_socket_ < 0) {
        std::cerr << "Failed to create CAN socket" << std::endl;
        return false;
    }
    
    // 获取接口索引
    struct ifreq ifr;
    strcpy(ifr.ifr_name, interface.c_str());
    if (ioctl(can_socket_, SIOCGIFINDEX, &ifr) < 0) {
        std::cerr << "Failed to get CAN interface index" << std::endl;
        ::close(can_socket_);
        can_socket_ = -1;
        return false;
    }
    
    // 绑定socket到CAN接口
    struct sockaddr_can addr;
    memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    
    if (bind(can_socket_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "Failed to bind CAN socket" << std::endl;
        ::close(can_socket_);
        can_socket_ = -1;
        return false;
    }
    
    // 重置统计信息
    resetStatistics();
    
    initialized_ = true;
    return true;
}

bool CAN_HAL::send(const CANFrame& frame) {
    if (!initialized_) {
        return false;
    }
    
    struct can_frame can_frame;
    memset(&can_frame, 0, sizeof(can_frame));
    
    // 设置CAN ID
    can_frame.can_id = frame.id;
    if (frame.extended) {
        can_frame.can_id |= CAN_EFF_FLAG;
    }
    
    // 设置数据长度
    can_frame.can_dlc = frame.dlc;
    if (can_frame.can_dlc > 8) {
        can_frame.can_dlc = 8;
    }
    
    // 复制数据
    memcpy(can_frame.data, frame.data, can_frame.can_dlc);
    
    // 发送帧
    ssize_t bytes_sent = ::send(can_socket_, &can_frame, sizeof(can_frame), 0);
    if (bytes_sent == sizeof(can_frame)) {
        tx_count_++;
        return true;
    } else {
        error_count_++;
        return false;
    }
}

bool CAN_HAL::sendData(uint32_t id, const uint8_t* data, uint8_t dlc, bool extended) {
    CANFrame frame;
    frame.id = id;
    frame.dlc = dlc;
    frame.extended = extended;
    frame.type = CANFrameType::DATA;
    
    if (dlc > 8) dlc = 8;
    memcpy(frame.data, data, dlc);
    
    return send(frame);
}

bool CAN_HAL::receive(CANFrame& frame, uint32_t timeout_ms) {
    if (!initialized_) {
        return false;
    }
    
    struct pollfd pfd;
    pfd.fd = can_socket_;
    pfd.events = POLLIN;
    
    int poll_result = poll(&pfd, 1, timeout_ms);
    if (poll_result <= 0) {
        return false; // 超时或错误
    }
    
    struct can_frame can_frame;
    ssize_t bytes_received = recv(can_socket_, &can_frame, sizeof(can_frame), 0);
    
    if (bytes_received == sizeof(can_frame)) {
        // 转换为我们的帧格式
        frame.id = can_frame.can_id & CAN_EFF_MASK;
        frame.extended = (can_frame.can_id & CAN_EFF_FLAG) != 0;
        frame.dlc = can_frame.can_dlc;
        frame.type = CANFrameType::DATA;
        memcpy(frame.data, can_frame.data, frame.dlc);
        frame.timestamp = 0; // TODO: 添加时间戳
        
        rx_count_++;
        return true;
    } else {
        error_count_++;
        return false;
    }
}

bool CAN_HAL::receiveNonBlocking(CANFrame& frame) {
    return receive(frame, 0);
}

bool CAN_HAL::setFilter(uint32_t id, uint32_t mask) {
    if (!initialized_) {
        return false;
    }
    
    struct can_filter filter;
    filter.can_id = id;
    filter.can_mask = mask;
    
    return setsockopt(can_socket_, SOL_CAN_RAW, CAN_RAW_FILTER,
                     &filter, sizeof(filter)) >= 0;
}

bool CAN_HAL::clearFilters() {
    if (!initialized_) {
        return false;
    }
    
    // 移除所有过滤器
    return setsockopt(can_socket_, SOL_CAN_RAW, CAN_RAW_FILTER,
                     nullptr, 0) >= 0;
}

void CAN_HAL::setReceiveCallback(CANReceiveCallback callback) {
    receive_callback_ = callback;
}

void CAN_HAL::receiveThreadFunction() {
    CANFrame frame;
    while (receive_thread_running_) {
        if (receive(frame, 100)) { // 100ms超时
            if (receive_callback_) {
                receive_callback_(frame);
            }
        }
    }
}

bool CAN_HAL::startReceiveThread() {
    if (!initialized_ || receive_thread_running_) {
        return false;
    }
    
    receive_thread_running_ = true;
    std::thread receive_thread(receiveThreadFunction);
    receive_thread.detach();
    
    return true;
}

void CAN_HAL::stopReceiveThread() {
    receive_thread_running_ = false;
}

void CAN_HAL::getStatistics(uint32_t& tx_count, uint32_t& rx_count, uint32_t& error_count) {
    tx_count = tx_count_;
    rx_count = rx_count_;
    error_count = error_count_;
}

void CAN_HAL::resetStatistics() {
    tx_count_ = 0;
    rx_count_ = 0;
    error_count_ = 0;
}

bool CAN_HAL::isBusOK() {
    if (!initialized_) {
        return false;
    }
    
    // 简单检查：如果socket有效且没有太多错误，认为总线正常
    return can_socket_ >= 0 && error_count_ < 100;
}

void CAN_HAL::close() {
    if (initialized_) {
        stopReceiveThread();
        
        if (can_socket_ >= 0) {
            ::close(can_socket_);
            can_socket_ = -1;
        }
        
        // 关闭CAN接口
        std::string cmd = "sudo ip link set " + interface_ + " down";
        system(cmd.c_str());
        
        initialized_ = false;
    }
}

bool CAN_HAL::isInitialized() {
return initialized_;
}

void CAN_HAL::getConfig(std::string& interface, uint32_t& bitrate) {
interface = interface_;
bitrate = bitrate_;
}

// 兼容电机模块的方法实现
int CAN_HAL::sendMessage(const CANMessage& msg) {
return send(msg) ? 0 : -1;
}

int CAN_HAL::receiveMessage(CANMessage& msg) {
return receiveNonBlocking(msg) ? 0 : -1;
}

} // namespace hal
} // namespace openexo
