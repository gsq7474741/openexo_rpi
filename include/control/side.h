/**
 * @file side.h
 * 
 * @brief 侧面控制类定义，管理单侧（左/右）外骨骼
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef SIDE_H
#define SIDE_H

#include "common/types.h"
#include "control/joint.h"
#include <memory>

// 使用common/types.h中定义的SideEnum
using SideType = openexo::SideEnum;

/**
 * @brief 侧面控制类，管理单侧外骨骼的所有关节
 */
class Side
{
public:
    Side(SideType type);
    virtual ~Side();
    
    /**
     * @brief 初始化侧面控制
     * 
     * @return 初始化是否成功
     */
    bool init();
    
    /**
     * @brief 更新侧面状态
     * 
     * @param side_data 侧面数据
     */
    void update(const openexo::SideData& side_data);
    
    /**
     * @brief 设置关节目标扭矩
     * 
     * @param hip_torque 髋关节扭矩
     * @param knee_torque 膝关节扭矩
     * @param ankle_torque 踝关节扭矩
     */
    void setJointTorques(float hip_torque, float knee_torque, float ankle_torque);
    
    /**
     * @brief 获取侧面状态
     * 
     * @return 侧面状态
     */
    openexo::SideState getState() const;
    
    /**
     * @brief 获取关节指针
     * 
     * @param type 关节类型
     * @return 关节指针
     */
    Joint* getJoint(JointType type);
    
    /**
     * @brief 重置侧面
     */
    void reset();
    
    /**
     * @brief 获取侧面类型
     * 
     * @return 侧面类型
     */
    SideType getType() const { return _type; }

private:
    SideType _type;                          ///< 侧面类型
    std::unique_ptr<Joint> _hip_joint;       ///< 髋关节
    std::unique_ptr<Joint> _knee_joint;      ///< 膝关节
    std::unique_ptr<Joint> _ankle_joint;     ///< 踝关节
    openexo::SideState _state;                        ///< 侧面状态
    bool _initialized;                       ///< 是否已初始化
    uint32_t _update_count;                  ///< 更新计数
    
    /**
     * @brief 获取关节的电机ID
     * 
     * @param joint_type 关节类型
     * @return 电机ID
     */
    int _getMotorId(JointType joint_type);
};

#endif // SIDE_H
