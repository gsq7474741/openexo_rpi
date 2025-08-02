/**
 * @file data_protocol.h
 * 
 * @brief 数据协议定义
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef DATA_PROTOCOL_H
#define DATA_PROTOCOL_H

#include "common/types.h"
#include <stdint.h>

/**
 * @brief 数据协议类
 */
class DataProtocol
{
public:
    DataProtocol();
    virtual ~DataProtocol();
    
    /**
     * @brief 编码传感器数据
     * 
     * @param sensor_data 传感器数据
     * @param buffer 输出缓冲区
     * @param buffer_size 缓冲区大小
     * @return 编码后的数据长度
     */
    size_t encodeSensorData(const openexo::SensorData& sensor_data, uint8_t* buffer, size_t buffer_size);
    
    /**
     * @brief 解码电机命令
     * 
     * @param buffer 输入缓冲区
     * @param buffer_size 缓冲区大小
     * @param motor_cmd 输出电机命令
     * @return 解码是否成功
     */
    bool decodeMotorCommand(const uint8_t* buffer, size_t buffer_size, openexo::MotorCommand& motor_cmd);

private:
    uint16_t _calculateChecksum(const uint8_t* data, size_t length);
};

#endif // DATA_PROTOCOL_H
