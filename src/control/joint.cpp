/**
 * @file joint.cpp
 * 
 * @brief 关节控制类实现
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "control/joint.h"
#include <iostream>
#include <cstring>
#include <cmath>

using namespace openexo;

Joint::Joint(openexo::JointTypeEnum type, int motor_id) : _type(type), _motor_id(motor_id)
{
    _initialized = false;
    _update_count = 0;
    _target_torque = 0.0f;
    _current_torque = 0.0f;
    _angle = 0.0f;
    _velocity = 0.0f;
    
    // 初始化状态
    memset(&_state, 0, sizeof(_state));
    _state.joint_id = motor_id;
    _state.is_enabled = false;
}

Joint::~Joint()
{
    // 析构函数
}

bool Joint::init()
{
    const char* joint_names[] = {"髋关节", "膝关节", "踝关节"};
    std::cout << "Joint: 初始化" << joint_names[static_cast<int>(_type)] << " (ID: " << _motor_id << ")" << std::endl;
    
    _initialized = true;
    _update_count = 0;
    _state.is_enabled = true;
    
    return true;
}

void Joint::update(const openexo::JointData& joint_data)
{
    if (!_initialized)
    {
        std::cerr << "Joint: 关节未初始化 (ID: " << _motor_id << ")" << std::endl;
        return;
    }
    
    _update_count++;
    
    // 更新关节角度
    float new_angle = _calculateAngle(joint_data);
    float dt = 0.001f;  // 假设1ms更新周期
    
    // 计算角速度
    _velocity = _calculateVelocity(new_angle, dt);
    _angle = new_angle;
    
    // 更新扭矩（这里简化处理）
    _current_torque = joint_data.torque_sensor_value;
    
    // 更新状态
    _state.angle = _angle;
    _state.velocity = _velocity;
    _state.torque = _current_torque;
    _state.target_torque = _target_torque;
    _state.timestamp = joint_data.timestamp;
    
    // 每1000次更新输出一次状态
    if (_update_count % 1000 == 0)
    {
        std::cout << "Joint " << _motor_id << ": 角度=" << _angle 
                  << "rad, 扭矩=" << _current_torque << "Nm" << std::endl;
    }
}

void Joint::setTargetTorque(float torque)
{
    _target_torque = torque;
    _state.target_torque = torque;
}

float Joint::getCurrentTorque() const
{
    return _current_torque;
}

float Joint::getAngle() const
{
    return _angle;
}

float Joint::getVelocity() const
{
    return _velocity;
}

openexo::JointState Joint::getState() const
{
    return _state;
}

void Joint::reset()
{
    std::cout << "Joint: 重置关节 (ID: " << _motor_id << ")" << std::endl;
    
    _update_count = 0;
    _target_torque = 0.0f;
    _current_torque = 0.0f;
    _angle = 0.0f;
    _velocity = 0.0f;
    
    _state.angle = 0.0f;
    _state.velocity = 0.0f;
    _state.torque = 0.0f;
    _state.target_torque = 0.0f;
}

float Joint::_calculateAngle(const openexo::JointData& joint_data)
{
    // 简化的角度计算
    // 实际应用中需要根据具体的传感器配置和标定参数
    // 假设使用IMU数据计算关节角度
    float angle = 0.0f;
    
    switch (_type)
    {
        case JointTypeEnum::HIP:
            // 髋关节角度计算
            angle = joint_data.imu_data.roll;
            break;
            
        case JointTypeEnum::KNEE:
            // 膝关节角度计算
            angle = joint_data.imu_data.pitch;
            break;
            
        case JointTypeEnum::ANKLE:
            // 踝关节角度计算
            angle = joint_data.imu_data.yaw;
            break;
            
        case JointTypeEnum::ELBOW:
            // 肘关节角度计算
            angle = joint_data.imu_data.roll;
            break;
    }
    
    return angle;
}

float Joint::_calculateVelocity(float current_angle, float dt)
{
    static float last_angle = 0.0f;
    
    if (dt > 0.0f)
    {
        float velocity = (current_angle - last_angle) / dt;
        last_angle = current_angle;
        return velocity;
    }
    
    return 0.0f;
}
