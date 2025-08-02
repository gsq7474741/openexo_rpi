/**
 * @file new_can_motor.cpp
 * 
 * @brief 新型CAN电机控制实现
 * 基于motor_doc.md中的协议规范
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "motor/new_can_motor.h"
#include <iostream>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <thread>
#include <chrono>

namespace openexo {

// 静态常量定义
const float NewCANMotor::CURRENT_RANGE = 33.0f;        // ±33A
const float NewCANMotor::VELOCITY_RANGE = 210.0f;      // ±210RPM
const float NewCANMotor::POSITION_RANGE = 360.0f;      // 0~360°
const int16_t NewCANMotor::DATA_MAX = 32767;           // 最大值
const int16_t NewCANMotor::DATA_MIN = -32767;          // 最小值
const uint16_t NewCANMotor::POS_DATA_MAX = 32767;      // 位置数据最大值

NewCANMotor::NewCANMotor(int motor_id, openexo::hal::CAN_HAL* can_interface) 
    : _motor_id(motor_id), _can_interface(can_interface)
{
    _initialized = false;
    _enabled = false;
    _update_count = 0;
    _current_mode = NewMotorMode::VELOCITY_LOOP;  // 默认速度环
    _feedback_mode = FeedbackMode::QUERY;         // 默认查询方式
    
    // 初始化频率控制参数
    _query_interval = 100;      // 默认每100次update调用查询一次（约0.05Hz，当update为5Hz时）
    _feedback_rate_hz = 100;    // 电机硬件反馈频率100Hz（根据官方协议）
    
    // 初始化目标值
    _target_current = 0.0f;
    _target_velocity = 0.0f;
    _target_position = 0.0f;
    
    // 初始化反馈值
    _current_current = 0.0f;
    _current_velocity = 0.0f;
    _current_position = 0.0f;
    _temperature = 0.0f;
    _fault_code = 0;
    
    // 初始化状态
    _state = {}; // 使用值初始化替代memset
    _state.motor_id = motor_id;
    _state.is_enabled = false;
}

NewCANMotor::~NewCANMotor()
{
    if (_initialized && _enabled)
    {
        setEnabled(false);
    }
}

bool NewCANMotor::init()
{
    std::cout << "NewCANMotor: 初始化电机 ID=" << _motor_id << std::endl;
    
    if (!_can_interface)
    {
        std::cerr << "NewCANMotor: CAN接口为空" << std::endl;
        return false;
    }
    
    if (_motor_id < 1 || _motor_id > 8)
    {
        std::cerr << "NewCANMotor: 无效的电机ID: " << _motor_id << std::endl;
        return false;
    }
    
    // 设置电机ID
    openexo::hal::CANMessage msg;
    msg.id = CAN_ID_SET_ID;
    msg.dlc = 8;
    memset(msg.data, 0, 8);
    msg.data[0] = static_cast<uint8_t>(_motor_id);
    
    int send_result = _can_interface->sendMessage(msg);
    std::cout << "NewCANMotor: sendMessage返回值: " << send_result << std::endl;
    if (send_result != 0)
    {
        std::cerr << "NewCANMotor: 设置电机ID失败，返回值: " << send_result << std::endl;
        return false;
    }
    std::cout << "NewCANMotor: 设置电机ID成功" << std::endl;
    
    // 等待一段时间让电机处理命令
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    
    // 设置默认模式为速度环
    if (!setMode(_current_mode))
    {
        std::cerr << "NewCANMotor: 设置默认模式失败" << std::endl;
        return false;
    }
    
    // 设置默认反馈方式
    if (!setFeedbackMode(_feedback_mode))
    {
        std::cerr << "NewCANMotor: 设置默认反馈方式失败" << std::endl;
        return false;
    }
    
    _initialized = true;
    std::cout << "NewCANMotor: 电机初始化完成 ID=" << _motor_id << std::endl;
    return true;
}

bool NewCANMotor::setMode(NewMotorMode mode)
{
    if (!_can_interface)
    {
        std::cerr << "NewCANMotor: CAN接口为空，无法设置模式" << std::endl;
        return false;
    }
    
    _sendModeCommand(mode);
    _current_mode = mode;
    
    std::cout << "NewCANMotor: 设置电机模式 ID=" << _motor_id 
              << " Mode=" << static_cast<int>(mode) << std::endl;
    return true;
}

bool NewCANMotor::setFeedbackMode(FeedbackMode feedback_mode)
{
    if (!_can_interface)
    {
        std::cerr << "NewCANMotor: CAN接口为空，无法设置反馈模式" << std::endl;
        return false;
    }
    
    _sendFeedbackCommand(feedback_mode);
    _feedback_mode = feedback_mode;
    
    std::cout << "NewCANMotor: 设置反馈模式 ID=" << _motor_id 
              << " FeedbackMode=" << static_cast<int>(feedback_mode) << std::endl;
    return true;
}

void NewCANMotor::setTargetCurrent(float current)
{
    if (_current_mode != NewMotorMode::CURRENT_LOOP)
    {
        std::cerr << "NewCANMotor: 当前不在电流环模式，无法设置电流" << std::endl;
        return;
    }
    
    // 限制电流范围
    current = std::max(-CURRENT_RANGE, std::min(CURRENT_RANGE, current));
    _target_current = current;
    
    int16_t can_data = _currentToCANData(current);
    _sendControlCommand(can_data);
}

void NewCANMotor::setTargetVelocity(float velocity)
{
    if (_current_mode != NewMotorMode::VELOCITY_LOOP)
    {
        std::cerr << "NewCANMotor: 当前不在速度环模式，无法设置速度" << std::endl;
        return;
    }
    
    // 限制速度范围
    velocity = std::max(-VELOCITY_RANGE, std::min(VELOCITY_RANGE, velocity));
    _target_velocity = velocity;
    
    int16_t can_data = _velocityToCANData(velocity);
    _sendControlCommand(can_data);
}

void NewCANMotor::setTargetPosition(float position)
{
    if (_current_mode != NewMotorMode::POSITION_LOOP)
    {
        std::cerr << "NewCANMotor: 当前不在位置环模式，无法设置位置" << std::endl;
        return;
    }
    
    // 限制位置范围
    position = std::max(0.0f, std::min(POSITION_RANGE, position));
    _target_position = position;
    
    uint16_t can_data = _positionToCANData(position);
    _sendControlCommand(static_cast<int16_t>(can_data));
}

float NewCANMotor::getCurrentCurrent() const
{
    return _current_current;
}

float NewCANMotor::getCurrentVelocity() const
{
    return _current_velocity;
}

float NewCANMotor::getCurrentPosition() const
{
    return _current_position;
}

float NewCANMotor::getTemperature() const
{
    return _temperature;
}

uint16_t NewCANMotor::getFaultCode() const
{
    return _fault_code;
}

bool NewCANMotor::queryStatus(const QueryType* query_types, int count, uint8_t custom_id)
{
    if (!_can_interface || count <= 0 || count > 3)
    {
        std::cerr << "NewCANMotor: 查询参数无效" << std::endl;
        return false;
    }
    
    openexo::hal::CANMessage msg;
    msg.id = CAN_ID_QUERY;
    msg.dlc = 8;
    memset(msg.data, 0, 8);
    
    msg.data[0] = static_cast<uint8_t>(_motor_id);
    for (int i = 0; i < count && i < 3; i++)
    {
        msg.data[1 + i] = static_cast<uint8_t>(query_types[i]);
    }
    msg.data[4] = custom_id;  // 自定义标识符
    
    return _can_interface->sendMessage(msg);
}

void NewCANMotor::update()
{
    if (!_initialized)
    {
        return;
    }
    
    _update_count++;
    
    // 如果是查询模式，按配置的间隔查询状态
    if (_feedback_mode == FeedbackMode::QUERY && (_update_count % _query_interval) == 0)
    {
        QueryType queries[] = {QueryType::VELOCITY, QueryType::POSITION, QueryType::FAULT_CODE};
        queryStatus(queries, 3, 0xAA);
    }
    
    // 处理接收到的CAN消息
    openexo::hal::CANMessage msg;
    while (openexo::hal::CAN_HAL::receiveMessage(msg) == 0)  // 使用静态方法
    {
        _processCANMessage(msg);
    }
    
    // 更新状态结构
    _state.current_torque = _current_current;  // 用电流代替扭矩
    _state.position = _current_position;
    _state.velocity = _current_velocity;
    _state.is_enabled = _enabled;
    // 注意：MotorStatus结构中没有fault_code字段，暂时注释掉
    // _state.fault_code = _fault_code;
}

void NewCANMotor::setEnabled(bool enabled)
{
    if (!_initialized)
    {
        std::cerr << "NewCANMotor: 电机未初始化，无法设置启用状态" << std::endl;
        return;
    }
    
    _enabled = enabled;
    _state.is_enabled = enabled;
    
    if (!enabled)
    {
        // 禁用时发送0值
        _sendControlCommand(0);
    }
    
    std::cout << "NewCANMotor: 电机" << (_enabled ? "启用" : "禁用") 
              << " ID=" << _motor_id << std::endl;
}

openexo::MotorStatus NewCANMotor::getState() const
{
    return _state;
}

void NewCANMotor::reset()
{
    std::cout << "NewCANMotor: 重置电机 ID=" << _motor_id << std::endl;
    
    // 停止电机
    setEnabled(false);
    
    // 重置目标值
    _target_current = 0.0f;
    _target_velocity = 0.0f;
    _target_position = 0.0f;
    
    // 发送0控制命令
    _sendControlCommand(0);
    
    // 重新初始化
    if (_initialized)
    {
        init();
    }
}

uint32_t NewCANMotor::_getControlCANID() const
{
    return (_motor_id <= 4) ? CAN_ID_MOTOR_1_4 : CAN_ID_MOTOR_5_8;
}

int NewCANMotor::_getMotorByteOffset() const
{
    // 电机1,5在字节0-1，电机2,6在字节2-3，电机3,7在字节4-5，电机4,8在字节6-7
    int motor_index = (_motor_id <= 4) ? (_motor_id - 1) : (_motor_id - 5);
    return motor_index * 2;
}

void NewCANMotor::_sendControlCommand(int16_t value)
{
    if (!_can_interface)
    {
        return;
    }
    
    openexo::hal::CANMessage msg;
    msg.id = _getControlCANID();
    msg.dlc = 8;
    memset(msg.data, 0, 8);
    
    int offset = _getMotorByteOffset();
    
    // 小端序存储16位数据
    msg.data[offset] = static_cast<uint8_t>(value & 0xFF);
    msg.data[offset + 1] = static_cast<uint8_t>((value >> 8) & 0xFF);
    
    _can_interface->sendMessage(msg);
}

void NewCANMotor::_sendModeCommand(NewMotorMode mode)
{
    if (!_can_interface)
    {
        return;
    }
    
    openexo::hal::CANMessage msg;
    msg.id = CAN_ID_SET_MODE;
    msg.dlc = 8;
    
    // 所有电机设置相同模式
    uint8_t mode_value = static_cast<uint8_t>(mode);
    for (int i = 0; i < 8; i++)
    {
        msg.data[i] = mode_value;
    }
    
    _can_interface->sendMessage(msg);
}

void NewCANMotor::_sendFeedbackCommand(FeedbackMode feedback_mode)
{
    if (!_can_interface)
    {
        return;
    }
    
    openexo::hal::CANMessage msg;
    msg.id = CAN_ID_SET_FEEDBACK;
    msg.dlc = 8;
    
    // 所有电机设置相同反馈模式
    uint8_t feedback_value = static_cast<uint8_t>(feedback_mode);
    for (int i = 0; i < 8; i++)
    {
        msg.data[i] = feedback_value;
    }
    
    _can_interface->sendMessage(msg);
}

void NewCANMotor::_processCANMessage(const openexo::hal::CANMessage& msg)
{
    // 根据官方协议，反馈报文标识符为 0x96 + 电机ID
    uint32_t expected_feedback_id = 0x96 + _motor_id;
    
    if (msg.id == expected_feedback_id && msg.dlc >= 8)
    {
        // 根据官方协议解析反馈数据格式：
        // [0][1]: 速度测量值 (高8位)(低8位)
        // [2][3]: 转矩电流值 (高8位)(低8位) 
        // [4][5]: 位置值 (高8位)(低8位)
        // [6]: 故障值
        // [7]: 当前模式
        
        // 解析速度 (大端序)
        int16_t velocity_data = (static_cast<int16_t>(msg.data[0]) << 8) | msg.data[1];
        _current_velocity = _canDataToVelocity(velocity_data);
        
        // 解析转矩电流 (大端序)
        int16_t current_data = (static_cast<int16_t>(msg.data[2]) << 8) | msg.data[3];
        _current_current = _canDataToCurrent(current_data);
        
        // 解析位置 (大端序)
        uint16_t position_data = (static_cast<uint16_t>(msg.data[4]) << 8) | msg.data[5];
        _current_position = _canDataToPosition(position_data);
        
        // 解析故障码
        _fault_code = msg.data[6];
        
        // 解析当前模式
        _current_mode = static_cast<NewMotorMode>(msg.data[7]);
        
        // 简化的反馈信息（可选）
        // std::cout << "[Motor" << _motor_id << "] V=" << std::fixed << std::setprecision(1) 
        //           << _current_velocity << "RPM I=" << std::setprecision(2) << _current_current 
        //           << "A P=" << std::setprecision(1) << _current_position << "°" << std::endl;
    }
    else if (msg.id == (0x200 + _motor_id))
    {
        // 处理模式设置反馈 (0x200 + 电机ID)
        if (msg.dlc >= 1)
        {
            _current_mode = static_cast<NewMotorMode>(msg.data[0]);
            std::cout << "[NewCANMotor] 模式设置反馈 ID=" << _motor_id 
                      << " 当前模式=" << static_cast<int>(_current_mode) << std::endl;
        }
    }
    else if (msg.id == (0x264 + _motor_id))
    {
        // 处理反馈方式设置反馈 (0x264 + 电机ID)
        if (msg.dlc >= 1)
        {
            _feedback_mode = static_cast<FeedbackMode>(msg.data[0]);
            std::cout << "[NewCANMotor] 反馈方式设置反馈 ID=" << _motor_id 
                      << " 反馈方式=" << static_cast<int>(_feedback_mode) << std::endl;
        }
    }
}

int16_t NewCANMotor::_currentToCANData(float current)
{
    // 根据官方文档：电流范围-33A~33A对应-32767~32767
    float scale_factor = 32767.0f / 33.0f;  // 约993.24
    int16_t result = static_cast<int16_t>(current * scale_factor);
    // 限制在官方范围内
    result = std::max(static_cast<int16_t>(-32767), std::min(static_cast<int16_t>(32767), result));
    return result;
}

int16_t NewCANMotor::_velocityToCANData(float velocity)
{
    // 根据官方文档：速度范围-210~210RPM对应-21000~21000
    // 即分辨率为0.01RPM
    float scale_factor = 100.0f;  // 1RPM = 100个数据单位
    int16_t result = static_cast<int16_t>(velocity * scale_factor);
    // 限制在官方范围内
    result = std::max(static_cast<int16_t>(-21000), std::min(static_cast<int16_t>(21000), result));
    return result;
}

uint16_t NewCANMotor::_positionToCANData(float position)
{
    // 根据官方文档：位置范围0~360°对应0~32767
    float scale_factor = 32767.0f / 360.0f;  // 约91.02 units per degree
    uint16_t result = static_cast<uint16_t>(position * scale_factor);
    // 限制在官方范围内
    result = std::min(static_cast<uint16_t>(32767), result);
    return result;
}

float NewCANMotor::_canDataToCurrent(int16_t can_data)
{
    // 根据官方文档：数据范围-32767~32767对应电流-33A~33A
    float scale_factor = 33.0f / 32767.0f;  // 约1.007mA per unit
    return static_cast<float>(can_data) * scale_factor;
}

float NewCANMotor::_canDataToVelocity(int16_t can_data)
{
    // 根据官方文档：数据范围-21000~21000对应速度-210~210RPM
    // 分辨率为0.01RPM
    return static_cast<float>(can_data) / 100.0f;
}

float NewCANMotor::_canDataToPosition(uint16_t can_data)
{
    // 根据官方文档：数据范围0~32767对应位置0~360°
    float scale_factor = 360.0f / 32767.0f;  // 约0.011 degrees per unit
    return static_cast<float>(can_data) * scale_factor;
}

void NewCANMotor::setQueryInterval(uint32_t interval_updates)
{
    if (interval_updates > 0) {
        _query_interval = interval_updates;
        std::cout << "[NewCANMotor] 设置查询间隔: " << interval_updates 
                  << " 次update调用" << std::endl;
    }
}

void NewCANMotor::setFeedbackRate(uint32_t rate_hz)
{
    if (rate_hz > 0) {
        _feedback_rate_hz = rate_hz;
        std::cout << "[NewCANMotor] 设置期望反馈采样率: " << rate_hz 
                  << " Hz" << std::endl;
        
        // 注意：实际的反馈采样率由电机硬件决定（100Hz），
        // 这个参数主要用于记录和显示期望值
    }
}

} // namespace openexo
