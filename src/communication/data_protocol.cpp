/**
 * @file data_protocol.cpp
 * 
 * @brief 数据协议实现（简化版本）
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "communication/data_protocol.h"
#include <cstring>

DataProtocol::DataProtocol()
{
}

DataProtocol::~DataProtocol()
{
}

size_t DataProtocol::encodeSensorData(const openexo::SensorData& sensor_data, uint8_t* buffer, size_t buffer_size)
{
    // 简化实现：直接复制结构体数据
    if (buffer_size < sizeof(openexo::SensorData))
    {
        return 0;
    }
    
    memcpy(buffer, &sensor_data, sizeof(openexo::SensorData));
    return sizeof(openexo::SensorData);
}

bool DataProtocol::decodeMotorCommand(const uint8_t* buffer, size_t buffer_size, openexo::MotorCommand& motor_cmd)
{
    // 简化实现：直接复制结构体数据
    if (buffer_size < sizeof(openexo::MotorCommand))
    {
        return false;
    }
    
    memcpy(&motor_cmd, buffer, sizeof(openexo::MotorCommand));
    return true;
}

uint16_t DataProtocol::_calculateChecksum(const uint8_t* data, size_t length)
{
    uint16_t checksum = 0;
    for (size_t i = 0; i < length; i++)
    {
        checksum += data[i];
    }
    return checksum;
}
