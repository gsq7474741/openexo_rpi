/**
 * @file exo_controller.cpp
 * 
 * @brief 外骨骼主控制器类实现
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "control/exo_controller.h"
#include <iostream>
#include <cstring>

using namespace openexo;

ExoController::ExoController() : Controller()
{
    _enabled = false;
    _control_mode = ControllerMode::IDLE;
    
    // 创建左右侧控制器
    _left_side = std::make_unique<Side>(SideEnum::LEFT);
    _right_side = std::make_unique<Side>(SideEnum::RIGHT);
}

ExoController::~ExoController()
{
    // 智能指针会自动清理
}

bool ExoController::init()
{
    std::cout << "ExoController: 初始化外骨骼主控制器" << std::endl;
    
    // 调用基类初始化
    if (!Controller::init())
    {
        std::cerr << "ExoController: 基类初始化失败" << std::endl;
        return false;
    }
    
    // 初始化左右侧
    bool success = true;
    success &= _left_side->init();
    success &= _right_side->init();
    
    if (success)
    {
        _enabled = true;
        _control_mode = ControllerMode::IDLE;
        _state.mode = ControllerMode::IDLE;
        std::cout << "ExoController: 外骨骼主控制器初始化成功" << std::endl;
    }
    else
    {
        std::cerr << "ExoController: 外骨骼主控制器初始化失败" << std::endl;
    }
    
    return success;
}

void ExoController::update(const openexo::SensorData& sensor_data, openexo::MotorCommand& motor_cmd)
{
    if (!_initialized)
    {
        std::cerr << "ExoController: 控制器未初始化" << std::endl;
        return;
    }
    
    // 调用基类更新
    Controller::update(sensor_data, motor_cmd);
    
    // 安全检查
    if (!_safetyCheck(sensor_data))
    {
        std::cerr << "ExoController: 安全检查失败，停止所有电机" << std::endl;
        _enabled = false;
        _control_mode = ControllerMode::EMERGENCY_STOP;
        _state.mode = ControllerMode::EMERGENCY_STOP;
        _state.error_code = 1;
        return;
    }
    
    // 如果未启用，停止所有电机
    if (!_enabled || _control_mode == ControllerMode::IDLE)
    {
        motor_cmd.left_hip_torque = 0.0f;
        motor_cmd.left_knee_torque = 0.0f;
        motor_cmd.left_ankle_torque = 0.0f;
        motor_cmd.right_hip_torque = 0.0f;
        motor_cmd.right_knee_torque = 0.0f;
        motor_cmd.right_ankle_torque = 0.0f;
        return;
    }
    
    // 更新左右侧控制器
    // 创建SideData结构体（简化实现）
    SideData left_side_data, right_side_data;
    // 这里应该根据实际传感器数据填充SideData
    // 暂时使用空数据进行编译
    _left_side->update(left_side_data);
    _right_side->update(right_side_data);
    
    // 执行控制算法
    _executeControlAlgorithm(sensor_data, motor_cmd);
    
    // 更新状态
    _state.mode = _control_mode;
    _state.last_update_time = sensor_data.timestamp;
}

void ExoController::setParameters(const ControllerParams& params)
{
    Controller::setParameters(params);
    
    // 这里可以添加特定于外骨骼的参数设置
    std::cout << "ExoController: 外骨骼参数已更新" << std::endl;
}

ControllerState ExoController::getState() const
{
    return Controller::getState();
}

void ExoController::reset()
{
    std::cout << "ExoController: 重置外骨骼主控制器" << std::endl;
    
    Controller::reset();
    
    // 重置左右侧
    _left_side->reset();
    _right_side->reset();
    
    _enabled = true;
    _control_mode = ControllerMode::IDLE;
    _state.mode = ControllerMode::IDLE;
    _state.error_code = 0;
}

Side* ExoController::getSide(SideType type)
{
    switch (type)
    {
        case SideEnum::LEFT:
            return _left_side.get();
        case SideEnum::RIGHT:
            return _right_side.get();
        default:
            return nullptr;
    }
}

void ExoController::setControlMode(ControllerMode mode)
{
    _control_mode = mode;
    _state.mode = mode;
    
    const char* mode_names[] = {"禁用", "待机", "主动", "被动", "紧急停止"};
    if (static_cast<int>(mode) >= 0 && static_cast<int>(mode) < 5)
    {
        std::cout << "ExoController: 控制模式设置为 " << mode_names[static_cast<int>(mode)] << std::endl;
    }
}

void ExoController::setEnabled(bool enabled)
{
    _enabled = enabled;
    
    if (enabled)
    {
        if (_control_mode == ControllerMode::IDLE)
        {
            _control_mode = ControllerMode::IDLE;
            _state.mode = ControllerMode::IDLE;
        }
        std::cout << "ExoController: 外骨骼已启用" << std::endl;
    }
    else
    {
        _control_mode = ControllerMode::IDLE;
        _state.mode = ControllerMode::IDLE;
        std::cout << "ExoController: 外骨骼已禁用" << std::endl;
    }
}

void ExoController::_executeControlAlgorithm(const SensorData& sensor_data, MotorCommand& motor_cmd)
{
    // 简化的控制算法实现
    // 实际应用中需要根据具体的控制策略实现
    
    switch (_control_mode)
    {
        case ControllerMode::IDLE:
            // 待机模式：保持零扭矩
            motor_cmd.left_hip_torque = 0.0f;
            motor_cmd.left_knee_torque = 0.0f;
            motor_cmd.left_ankle_torque = 0.0f;
            motor_cmd.right_hip_torque = 0.0f;
            motor_cmd.right_knee_torque = 0.0f;
            motor_cmd.right_ankle_torque = 0.0f;
            break;
            
        case ControllerMode::RUNNING:
            // 主动模式：基于传感器数据计算辅助扭矩
            // 这里是简化的示例，实际需要复杂的控制算法
            {
                float assist_gain = 0.1f;  // 辅助增益
                
                // 基于FSR和IMU数据计算辅助扭矩
                // 使用实际可用的传感器数据字段
                motor_cmd.left_hip_torque = sensor_data.left_torque * assist_gain;
                motor_cmd.left_knee_torque = sensor_data.left_torque * assist_gain * 0.8f;
                motor_cmd.left_ankle_torque = sensor_data.left_torque * assist_gain * 0.6f;
                
                motor_cmd.right_hip_torque = sensor_data.right_torque * assist_gain;
                motor_cmd.right_knee_torque = sensor_data.right_torque * assist_gain * 0.8f;
                motor_cmd.right_ankle_torque = sensor_data.right_torque * assist_gain * 0.6f;
            }
            break;
            
        case ControllerMode::CALIBRATING:
            // 被动模式：提供阻尼
            {
                float damping_gain = 0.05f;
                
                motor_cmd.left_hip_torque = -_left_side->getJoint(JointTypeEnum::HIP)->getVelocity() * damping_gain;
                motor_cmd.left_knee_torque = -_left_side->getJoint(JointTypeEnum::KNEE)->getVelocity() * damping_gain;
                motor_cmd.left_ankle_torque = -_left_side->getJoint(JointTypeEnum::ANKLE)->getVelocity() * damping_gain;
                motor_cmd.right_hip_torque = -_right_side->getJoint(JointTypeEnum::HIP)->getVelocity() * damping_gain;
                motor_cmd.right_knee_torque = -_right_side->getJoint(JointTypeEnum::KNEE)->getVelocity() * damping_gain;
                motor_cmd.right_ankle_torque = -_right_side->getJoint(JointTypeEnum::ANKLE)->getVelocity() * damping_gain;
            }
            break;
            
        default:
            // 其他模式：停止所有电机
            motor_cmd.left_hip_torque = 0.0f;
            motor_cmd.left_knee_torque = 0.0f;
            motor_cmd.left_ankle_torque = 0.0f;
            motor_cmd.right_hip_torque = 0.0f;
            motor_cmd.right_knee_torque = 0.0f;
            motor_cmd.right_ankle_torque = 0.0f;
            break;
    }
    
    // 设置扭矩到各侧
    _left_side->setJointTorques(motor_cmd.left_hip_torque, 
                               motor_cmd.left_knee_torque, 
                               motor_cmd.left_ankle_torque);
    _right_side->setJointTorques(motor_cmd.right_hip_torque, 
                                motor_cmd.right_knee_torque, 
                                motor_cmd.right_ankle_torque);
}

bool ExoController::_safetyCheck(const openexo::SensorData& sensor_data)
{
    // 简化的安全检查
    // 实际应用中需要更全面的安全检查
    
    // 检查传感器数据有效性
    if (sensor_data.timestamp == 0)
    {
        std::cerr << "ExoController: 传感器时间戳无效" << std::endl;
        return false;
    }
    
    // 检查IMU数据范围
    const float max_accel = 50.0f;  // 最大加速度 (m/s²)
    if (abs(sensor_data.accel_x) > max_accel ||
        abs(sensor_data.accel_y) > max_accel ||
        abs(sensor_data.accel_z) > max_accel)
    {
        std::cerr << "ExoController: IMU加速度超出安全范围" << std::endl;
        return false;
    }
    
    // 检查扭矩传感器数据范围
    const float max_torque = 100.0f;  // 最大扭矩 (Nm)
    if (abs(sensor_data.left_torque) > max_torque ||
        abs(sensor_data.right_torque) > max_torque)
    {
        std::cerr << "ExoController: 扭矩传感器数据超出安全范围" << std::endl;
        return false;
    }
    
    return true;
}
