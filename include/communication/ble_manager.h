/**
 * @file ble_manager.h
 * 
 * @brief 蓝牙管理器接口定义
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef BLE_MANAGER_H
#define BLE_MANAGER_H

#include "common/types.h"
#include <stdint.h>
#include <string>
#include <functional>

/**
 * @brief 蓝牙连接状态
 */
enum BLEConnectionState
{
    BLE_DISCONNECTED = 0,
    BLE_CONNECTING,
    BLE_CONNECTED,
    BLE_ERROR
};

/**
 * @brief 蓝牙消息回调函数类型
 */
typedef std::function<void(const uint8_t* data, size_t length)> BLEMessageCallback;

/**
 * @brief 蓝牙管理器类
 */
class BLEManager
{
public:
    BLEManager();
    virtual ~BLEManager();
    
    /**
     * @brief 初始化蓝牙管理器
     * 
     * @return 初始化是否成功
     */
    bool init();
    
    /**
     * @brief 启动蓝牙服务
     * 
     * @param device_name 设备名称
     * @return 启动是否成功
     */
    bool start(const std::string& device_name);
    
    /**
     * @brief 停止蓝牙服务
     */
    void stop();
    
    /**
     * @brief 发送数据
     * 
     * @param data 数据指针
     * @param length 数据长度
     * @return 发送是否成功
     */
    bool sendData(const uint8_t* data, size_t length);
    
    /**
     * @brief 设置消息接收回调
     * 
     * @param callback 回调函数
     */
    void setMessageCallback(BLEMessageCallback callback);
    
    /**
     * @brief 获取连接状态
     * 
     * @return 连接状态
     */
    BLEConnectionState getConnectionState() const;
    
    /**
     * @brief 更新蓝牙管理器状态
     */
    void update();
    
    /**
     * @brief 获取连接的设备地址
     * 
     * @return 设备地址
     */
    std::string getConnectedDeviceAddress() const;

private:
    BLEConnectionState _connection_state;    ///< 连接状态
    std::string _device_name;               ///< 设备名称
    std::string _connected_device_addr;     ///< 连接的设备地址
    BLEMessageCallback _message_callback;   ///< 消息回调
    bool _initialized;                      ///< 是否已初始化
    bool _running;                          ///< 是否正在运行
    
    // BlueZ相关的私有成员（简化实现）
    void* _adapter;                         ///< 蓝牙适配器
    void* _advertisement;                   ///< 广告对象
    void* _service;                         ///< 服务对象
    
    /**
     * @brief 初始化BlueZ适配器
     * 
     * @return 初始化是否成功
     */
    bool _initAdapter();
    
    /**
     * @brief 创建GATT服务
     * 
     * @return 创建是否成功
     */
    bool _createService();
    
    /**
     * @brief 开始广告
     * 
     * @return 开始是否成功
     */
    bool _startAdvertising();
    
    /**
     * @brief 处理连接事件
     * 
     * @param device_addr 设备地址
     */
    void _handleConnection(const std::string& device_addr);
    
    /**
     * @brief 处理断开连接事件
     */
    void _handleDisconnection();
    
    /**
     * @brief 处理接收到的数据
     * 
     * @param data 数据指针
     * @param length 数据长度
     */
    void _handleReceivedData(const uint8_t* data, size_t length);
};

#endif // BLE_MANAGER_H
