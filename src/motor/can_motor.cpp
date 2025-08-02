/**
 * @file can_motor.cpp
 * 
 * @brief CAN电机控制实现
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "motor/can_motor.h"
#include <iostream>
#include <cstring>
#include <cmath>

CANMotor::CANMotor(int motor_id, openexo::hal::CAN_HAL* can_interface) 
    : _motor_id(motor_id), _can_interface(can_interface)
{
    _initialized = false;
    _enabled = false;
    _update_count = 0;
    _target_torque = 0.0f;
    _current_torque = 0.0f;
    _position = 0.0f;
    _velocity = 0.0f;
    
    // 初始化状态
    memset(&_state, 0, sizeof(_state));
    _state.motor_id = motor_id;
    _state.is_enabled = false;
}

CANMotor::~CANMotor()
{
    if (_initialized && _enabled)
    {
        setEnabled(false);
    }
}

bool CANMotor::init()
{
    std::cout << "CANMotor: 初始化电机 ID=" << _motor_id << std::endl;
    
    if (!_can_interface)
    {
        std::cerr << "CANMotor: CAN接口为空" << std::endl;
        return false;
    }
    
    // 发送初始化命令
    openexo::hal::CANMessage init_msg;
    init_msg.id = 0x200 + _motor_id;  // 标准CAN ID格式
    init_msg.dlc = 8;
    memset(init_msg.data, 0, 8);
    init_msg.data[0] = 0x01;  // 初始化命令
    
    if (_can_interface->sendMessage(init_msg) != 0)
    {
        std::cerr << "CANMotor: 发送初始化命令失败" << std::endl;
        return false;
    }
    
    _initialized = true;
    _state.is_enabled = false;
    
    std::cout << "CANMotor: 电机 ID=" << _motor_id << " 初始化成功" << std::endl;
    return true;
}

void CANMotor::setTargetTorque(float torque)
{
    if (!_initialized || !_enabled)
    {
        return;
    }
    
    // 限制扭矩范围
    const float MAX_TORQUE = 50.0f;  // 最大扭矩 50Nm
    torque = std::max(-MAX_TORQUE, std::min(MAX_TORQUE, torque));
    
    _target_torque = torque;
    _state.target_torque = torque;
    
    // 发送扭矩命令
    _sendTorqueCommand(torque);
}

float CANMotor::getCurrentTorque() const
{
    return _current_torque;
}

float CANMotor::getPosition() const
{
    return _position;
}

float CANMotor::getVelocity() const
{
    return _velocity;
}

void CANMotor::update()
{
    if (!_initialized)
    {
        return;
    }
    
    _update_count++;
    
    // 接收CAN消息
    openexo::hal::CANMessage msg;
    while (_can_interface->receiveMessage(msg) == 0)
    {
        // 检查是否是本电机的消息
        if ((msg.id & 0xFF) == _motor_id)
        {
            _processCANMessage(msg);
        }
    }
    
    // 更新状态
    _state.current_torque = _current_torque;
    _state.position = _position;
    _state.velocity = _velocity;
    _state.timestamp = _update_count;  // 简化的时间戳
    
    // 每1000次更新输出一次状态
    if (_update_count % 1000 == 0)
    {
        std::cout << "CANMotor " << _motor_id << ": 扭矩=" << _current_torque 
                  << "Nm, 位置=" << _position << "rad" << std::endl;
    }
}

void CANMotor::setEnabled(bool enabled)
{
    if (!_initialized)
    {
        std::cerr << "CANMotor: 电机未初始化，无法设置启用状态" << std::endl;
        return;
    }
    
    _enabled = enabled;
    _state.is_enabled = enabled;
    
    // 发送启用/禁用命令
    openexo::hal::CANMessage cmd_msg;
    cmd_msg.id = 0x200 + _motor_id;
    cmd_msg.dlc = 8;
    memset(cmd_msg.data, 0, 8);
    cmd_msg.data[0] = enabled ? 0x02 : 0x03;  // 启用/禁用命令
    
    _can_interface->sendMessage(cmd_msg);
    
    if (enabled)
    {
        std::cout << "CANMotor: 电机 ID=" << _motor_id << " 已启用" << std::endl;
    }
    else
    {
        std::cout << "CANMotor: 电机 ID=" << _motor_id << " 已禁用" << std::endl;
        _target_torque = 0.0f;
        _sendTorqueCommand(0.0f);
    }
}

openexo::MotorStatus CANMotor::getState() const
{
    return _state;
}

void CANMotor::reset()
{
    std::cout << "CANMotor: 重置电机 ID=" << _motor_id << std::endl;
    
    _update_count = 0;
    _target_torque = 0.0f;
    _current_torque = 0.0f;
    _position = 0.0f;
    _velocity = 0.0f;
    
    // 发送重置命令
    if (_initialized)
    {
        openexo::hal::CANMessage reset_msg;
        reset_msg.id = 0x200 + _motor_id;
        reset_msg.dlc = 8;
        memset(reset_msg.data, 0, 8);
        reset_msg.data[0] = 0x04;  // 重置命令
        
        _can_interface->sendMessage(reset_msg);
    }
    
    // 重置状态
    memset(&_state, 0, sizeof(_state));
    _state.motor_id = _motor_id;
    _state.is_enabled = _enabled;
}

void CANMotor::_sendTorqueCommand(float torque)
{
    if (!_can_interface)
    {
        return;
    }
    
    openexo::hal::CANMessage torque_msg;
    torque_msg.id = 0x300 + _motor_id;  // 扭矩命令ID
    torque_msg.dlc = 8;
    memset(torque_msg.data, 0, 8);
    
    // 将扭矩转换为CAN数据
    uint16_t torque_data = _torqueToCANData(torque);
    torque_msg.data[0] = (torque_data >> 8) & 0xFF;  // 高字节
    torque_msg.data[1] = torque_data & 0xFF;         // 低字节
    
    _can_interface->sendMessage(torque_msg);
}

void CANMotor::_processCANMessage(const openexo::hal::CANMessage& msg)
{
    // 根据CAN ID判断消息类型
    uint16_t msg_type = (msg.id >> 8) & 0xFF;
    
    switch (msg_type)
    {
        case 0x04:  // 状态反馈消息
            {
                // 解析扭矩数据
                uint16_t torque_data = (msg.data[0] << 8) | msg.data[1];
                _current_torque = _canDataToTorque(torque_data);
                
                // 解析位置数据
                uint16_t pos_data = (msg.data[2] << 8) | msg.data[3];
                _position = (float)pos_data / 1000.0f;  // 假设位置数据单位为毫弧度
                
                // 解析速度数据
                uint16_t vel_data = (msg.data[4] << 8) | msg.data[5];
                _velocity = (float)vel_data / 1000.0f;  // 假设速度数据单位为毫弧度/秒
            }
            break;
            
        case 0x05:  // 错误消息
            {
                uint8_t error_code = msg.data[0];
                std::cerr << "CANMotor " << _motor_id << ": 错误代码 " << (int)error_code << std::endl;
                _state.error_code = error_code;
            }
            break;
            
        default:
            // 未知消息类型
            break;
    }
}

uint16_t CANMotor::_torqueToCANData(float torque)
{
    // 将扭矩值转换为16位CAN数据
    // 假设扭矩范围为 -50Nm 到 +50Nm，对应 0 到 65535
    const float TORQUE_RANGE = 100.0f;  // ±50Nm
    const float TORQUE_OFFSET = 50.0f;  // 偏移量
    
    float normalized_torque = (torque + TORQUE_OFFSET) / TORQUE_RANGE;
    normalized_torque = std::max(0.0f, std::min(1.0f, normalized_torque));
    
    return (uint16_t)(normalized_torque * 65535.0f);
}

float CANMotor::_canDataToTorque(uint16_t can_data)
{
    // 将16位CAN数据转换为扭矩值
    const float TORQUE_RANGE = 100.0f;  // ±50Nm
    const float TORQUE_OFFSET = 50.0f;  // 偏移量
    
    float normalized_torque = (float)can_data / 65535.0f;
    return (normalized_torque * TORQUE_RANGE) - TORQUE_OFFSET;
}
