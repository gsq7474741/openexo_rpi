#ifndef HAL_CAN_HAL_H
#define HAL_CAN_HAL_H

#include <cstdint>
#include <string>
#include <functional>

namespace openexo {
namespace hal {

// CAN帧类型
enum class CANFrameType {
    DATA = 0,
    REMOTE = 1,
    ERROR = 2,
    OVERLOAD = 3
};

// CAN帧结构
struct CANFrame {
    uint32_t id;                // CAN ID
    uint8_t data[8];           // 数据
    uint8_t dlc;               // 数据长度
    CANFrameType type;         // 帧类型
    bool extended;             // 是否为扩展帧
    uint64_t timestamp;        // 时间戳
};

// CAN接收回调函数类型
using CANReceiveCallback = std::function<void(const CANFrame&)>;

// 为了兼容电机模块，提供CANMessage类型别名
using CANMessage = CANFrame;

/**
 * @brief CAN总线硬件抽象层
 * 提供统一的CAN操作接口，底层使用SocketCAN
 */
class CAN_HAL {
public:
    /**
     * @brief 初始化CAN总线
     * @param interface CAN接口名称 (如 "can0")
     * @param bitrate 波特率 (如 250000, 500000, 1000000)
     * @return true 初始化成功
     * @return false 初始化失败
     */
    static bool init(const std::string& interface = "can0", uint32_t bitrate = 500000);

    /**
     * @brief 发送CAN帧
     * @param frame 要发送的CAN帧
     * @return true 发送成功
     * @return false 发送失败
     */
    static bool send(const CANFrame& frame);

    /**
     * @brief 发送数据帧
     * @param id CAN ID
     * @param data 数据
     * @param dlc 数据长度
     * @param extended 是否为扩展帧
     * @return true 发送成功
     * @return false 发送失败
     */
    static bool sendData(uint32_t id, const uint8_t* data, uint8_t dlc, bool extended = false);

    /**
     * @brief 接收CAN帧（阻塞）
     * @param frame 接收的CAN帧
     * @param timeout_ms 超时时间（毫秒），0表示无限等待
     * @return true 接收成功
     * @return false 接收失败或超时
     */
    static bool receive(CANFrame& frame, uint32_t timeout_ms = 0);

    /**
     * @brief 接收CAN帧（非阻塞）
     * @param frame 接收的CAN帧
     * @return true 接收成功
     * @return false 没有数据可接收
     */
    static bool receiveNonBlocking(CANFrame& frame);
    
    /**
     * @brief 发送CAN消息（兼容电机模块）
     * @param msg CAN消息
     * @return 0 发送成功，非0 发送失败
     */
    static int sendMessage(const CANMessage& msg);
    
    /**
     * @brief 接收CAN消息（兼容电机模块）
     * @param msg 接收的CAN消息
     * @return 0 接收成功，非0 接收失败或无数据
     */
    static int receiveMessage(CANMessage& msg);

    /**
     * @brief 设置接收过滤器
     * @param id 过滤ID
     * @param mask 过滤掩码
     * @return true 设置成功
     * @return false 设置失败
     */
    static bool setFilter(uint32_t id, uint32_t mask);

    /**
     * @brief 清除所有过滤器
     * @return true 清除成功
     * @return false 清除失败
     */
    static bool clearFilters();

    /**
     * @brief 设置接收回调函数
     * @param callback 回调函数
     */
    static void setReceiveCallback(CANReceiveCallback callback);

    /**
     * @brief 启动接收线程
     * @return true 启动成功
     * @return false 启动失败
     */
    static bool startReceiveThread();

    /**
     * @brief 停止接收线程
     */
    static void stopReceiveThread();

    /**
     * @brief 获取CAN总线统计信息
     * @param tx_count 发送帧数
     * @param rx_count 接收帧数
     * @param error_count 错误帧数
     */
    static void getStatistics(uint32_t& tx_count, uint32_t& rx_count, uint32_t& error_count);

    /**
     * @brief 重置统计信息
     */
    static void resetStatistics();

    /**
     * @brief 检查CAN总线状态
     * @return true 总线正常
     * @return false 总线错误
     */
    static bool isBusOK();

    /**
     * @brief 关闭CAN总线
     */
    static void close();

    /**
     * @brief 检查初始化状态
     * @return true 已初始化
     * @return false 未初始化
     */
    static bool isInitialized();

    /**
     * @brief 获取当前配置
     * @param interface 接口名称
     * @param bitrate 波特率
     */
    static void getConfig(std::string& interface, uint32_t& bitrate);

private:
    static int can_socket_;
    static std::string interface_;
    static uint32_t bitrate_;
    static bool initialized_;
    static bool receive_thread_running_;
    static CANReceiveCallback receive_callback_;
    
    // 统计信息
    static uint32_t tx_count_;
    static uint32_t rx_count_;
    static uint32_t error_count_;

    /**
     * @brief 接收线程函数
     */
    static void receiveThreadFunction();

    /**
     * @brief 配置CAN接口
     * @param interface 接口名称
     * @param bitrate 波特率
     * @return true 配置成功
     * @return false 配置失败
     */
    static bool configureInterface(const std::string& interface, uint32_t bitrate);
};

} // namespace hal
} // namespace openexo

#endif // HAL_CAN_HAL_H
