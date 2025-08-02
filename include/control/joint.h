/**
 * @file joint.h
 * 
 * @brief 关节控制类定义，适配原Arduino Joint类
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef JOINT_H
#define JOINT_H

#include "common/types.h"
#include <stdint.h>

// 使用common/types.h中定义的JointTypeEnum
using JointType = openexo::JointTypeEnum;

/**
 * @brief 关节控制类
 */
class Joint
{
public:
    Joint(openexo::JointTypeEnum type, int motor_id);
    virtual ~Joint();
    
    /**
     * @brief 初始化关节
     * 
     * @return 初始化是否成功
     */
    bool init();
    
    /**
     * @brief 更新关节状态
     * 
     * @param joint_data 关节数据
     */
    void update(const openexo::JointData& joint_data);
    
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
     * @brief 获取关节角度
     * 
     * @return 关节角度（弧度）
     */
    float getAngle() const;
    
    /**
     * @brief 获取关节角速度
     * 
     * @return 关节角速度（弧度/秒）
     */
    float getVelocity() const;
    
    /**
     * @brief 获取关节状态
     * 
     * @return 关节状态
     */
    openexo::JointState getState() const;
    
    /**
     * @brief 重置关节
     */
    void reset();
    
    /**
     * @brief 获取关节类型
     * 
     * @return 关节类型
     */
    JointType getType() const { return _type; }
    
    /**
     * @brief 获取电机ID
     * 
     * @return 电机ID
     */
    int getMotorId() const { return _motor_id; }

private:
    openexo::JointTypeEnum _type;             ///< 关节类型
    int _motor_id;               ///< 电机ID
    openexo::JointState _state;           ///< 关节状态
    float _target_torque;        ///< 目标扭矩
    float _current_torque;       ///< 当前扭矩
    float _angle;                ///< 关节角度
    float _velocity;             ///< 关节角速度
    bool _initialized;           ///< 是否已初始化
    uint32_t _update_count;      ///< 更新计数
    
    /**
     * @brief 计算关节角度（从传感器数据）
     * 
     * @param joint_data 关节数据
     * @return 计算的角度
     */
    float _calculateAngle(const openexo::JointData& joint_data);
    
    /**
     * @brief 计算关节角速度
     * 
     * @param current_angle 当前角度
     * @param dt 时间间隔
     * @return 计算的角速度
     */
    float _calculateVelocity(float current_angle, float dt);
};

#endif // JOINT_H
