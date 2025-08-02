/**
 * @file can_motor.h
 * 
 * @brief CAN电机控制接口定义
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef CAN_MOTOR_H
#define CAN_MOTOR_H

#include "common/types.h"
#include "hal/can_hal.h"
#include <stdint.h>

/**
 * @brief CAN电机控制类
 */
class CANMotor
{
public:
    CANMotor(int motor_id, openexo::hal::CAN_HAL* can_interface);
    virtual ~CANMotor();
    
    /**
     * @brief 初始化电机
     * 
     * @return 初始化是否成功
     */
    bool init();
    
    /**
     * @brief 设置目标扭矩
     * 
     * @param torque 目标扭矩（Nm）
     */
    void setTargetTorque(float torque);
    
    /**
     * @brief 获取当前扭矩
     * 
     * @return 当前扭矩（Nm）
     */
    float getCurrentTorque() const;
    
    /**
     * @brief 获取电机位置
     * 
     * @return 电机位置（弧度）
     */
    float getPosition() const;
    
    /**
     * @brief 获取电机速度
     * 
     * @return 电机速度（弧度/秒）
     */
    float getVelocity() const;
    
    /**
     * @brief 更新电机状态
     */
    void update();
    
    /**
     * @brief 启用/禁用电机
     * 
     * @param enabled 是否启用
     */
    void setEnabled(bool enabled);
    
    /**
     * @brief 获取电机状态
     * 
     * @return 电机状态
     */
    openexo::MotorStatus getState() const;
    
    /**
     * @brief 重置电机
     */
    void reset();

private:
    int _motor_id;               ///< 电机ID
    openexo::hal::CAN_HAL* _can_interface;     ///< CAN接口
    openexo::MotorStatus _state;           ///< 电机状态
    float _target_torque;        ///< 目标扭矩
    float _current_torque;       ///< 当前扭矩
    float _position;             ///< 电机位置
    float _velocity;             ///< 电机速度
    bool _enabled;               ///< 是否启用
    bool _initialized;           ///< 是否已初始化
    uint32_t _update_count;      ///< 更新计数
    
    /**
     * @brief 发送扭矩命令
     * 
     * @param torque 扭矩值
     */
    void _sendTorqueCommand(float torque);
    
    /**
     * @brief 处理接收到的CAN消息
     * 
     * @param msg CAN消息
     */
    void _processCANMessage(const openexo::hal::CANMessage& msg);
    
    /**
     * @brief 将扭矩值转换为CAN数据
     * 
     * @param torque 扭矩值
     * @return CAN数据
     */
    uint16_t _torqueToCANData(float torque);
    
    /**
     * @brief 将CAN数据转换为扭矩值
     * 
     * @param can_data CAN数据
     * @return 扭矩值
     */
    float _canDataToTorque(uint16_t can_data);
};

#endif // CAN_MOTOR_H
