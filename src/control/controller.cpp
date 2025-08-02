/**
 * @file controller.cpp
 * 
 * @brief 控制器基类实现
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "control/controller.h"
#include <iostream>
#include <cstring>

using namespace openexo;

Controller::Controller()
{
    _initialized = false;
    _update_count = 0;
    
    // 初始化状态
    memset(&_state, 0, sizeof(_state));
    memset(&_params, 0, sizeof(_params));
    
    _state.mode = ControllerMode::IDLE;
    _state.error_code = 0;
}

Controller::~Controller()
{
    // 基类析构函数
}

bool Controller::init()
{
    std::cout << "Controller: 初始化控制器" << std::endl;
    
    // 基类初始化逻辑
    _initialized = true;
    _update_count = 0;
    _state.mode = ControllerMode::IDLE;
    _state.error_code = 0;
    
    return true;
}

void Controller::update(const openexo::SensorData& sensor_data, openexo::MotorCommand& motor_cmd)
{
    if (!_initialized)
    {
        std::cout << "Controller: 更新控制器 (模式: " << static_cast<int>(_state.mode) << ")" << std::endl;
        return;
    }
    
    _update_count++;
    
    // 基类默认行为：停止所有电机
    motor_cmd.left_hip_torque = 0.0f;
    motor_cmd.left_knee_torque = 0.0f;
    motor_cmd.left_ankle_torque = 0.0f;
    motor_cmd.right_hip_torque = 0.0f;
    motor_cmd.right_knee_torque = 0.0f;
    motor_cmd.right_ankle_torque = 0.0f;
    
    motor_cmd.timestamp = sensor_data.timestamp;
    
    // 更新状态
    _state.last_update_time = sensor_data.timestamp;
    
    // 每1000次更新输出一次状态
    if (_update_count % 1000 == 0)
    {
        std::cout << "Controller: 更新计数 " << _update_count 
                  << ", 模式: " << static_cast<int>(_state.mode) << std::endl;
    }
}

void Controller::setParameters(const openexo::ControllerParams& params)
{
    _params = params;
    std::cout << "Controller: 参数已更新" << std::endl;
}

openexo::ControllerState Controller::getState() const
{
    return _state;
}

void Controller::reset()
{
    std::cout << "Controller: 重置控制器" << std::endl;
    
    _update_count = 0;
    _state.mode = ControllerMode::IDLE;
    _state.error_code = 0;
    _state.last_update_time = 0;
}
