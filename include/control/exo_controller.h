/**
 * @file exo_controller.h
 * 
 * @brief 外骨骼主控制器类定义，管理整个外骨骼系统
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef EXO_CONTROLLER_H
#define EXO_CONTROLLER_H

#include "common/types.h"
#include "control/controller.h"
#include "control/side.h"
#include <memory>

/**
 * @brief 外骨骼主控制器类
 */
class ExoController : public Controller
{
public:
    ExoController();
    virtual ~ExoController();
    
    /**
     * @brief 初始化外骨骼控制器
     * 
     * @return 初始化是否成功
     */
    bool init() override;
    
    /**
     * @brief 更新控制器状态
     * 
     * @param sensor_data 传感器数据
     * @param motor_cmd 输出的电机命令
     */
    void update(const openexo::SensorData& sensor_data, openexo::MotorCommand& motor_cmd) override;
    
    /**
     * @brief 设置控制器参数
     * 
     * @param params 控制器参数
     */
    void setParameters(const openexo::ControllerParams& params) override;
    
    /**
     * @brief 获取控制器状态
     * 
     * @return 控制器状态
     */
    openexo::ControllerState getState() const override;
    
    /**
     * @brief 重置控制器
     */
    void reset() override;
    
    /**
     * @brief 获取侧面控制器
     * 
     * @param type 侧面类型
     * @return 侧面控制器指针
     */
    Side* getSide(SideType type);
    
    /**
     * @brief 设置控制模式
     * 
     * @param mode 控制模式
     */
    void setControlMode(openexo::ControllerMode mode);
    
    /**
     * @brief 启用/禁用外骨骼
     * 
     * @param enabled 是否启用
     */
    void setEnabled(bool enabled);

private:
    std::unique_ptr<Side> _left_side;    ///< 左侧控制器
    std::unique_ptr<Side> _right_side;   ///< 右侧控制器
    bool _enabled;                       ///< 是否启用
    openexo::ControllerMode _control_mode;        ///< 控制模式
    
    /**
     * @brief 执行控制算法
     * 
     * @param sensor_data 传感器数据
     * @param motor_cmd 输出的电机命令
     */
    void _executeControlAlgorithm(const openexo::SensorData& sensor_data, openexo::MotorCommand& motor_cmd);
    
    /**
     * @brief 安全检查
     * 
     * @param sensor_data 传感器数据
     * @return 是否安全
     */
    bool _safetyCheck(const openexo::SensorData& sensor_data);
};

#endif // EXO_CONTROLLER_H
