/**
 * @file controller.h
 * 
 * @brief 控制器基类定义，适配原Arduino Controller类
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "common/types.h"
#include <stdint.h>

/**
 * @brief 控制器基类
 */
class Controller
{
public:
    Controller();
    virtual ~Controller();
    
    /**
     * @brief 初始化控制器
     * 
     * @return 初始化是否成功
     */
    virtual bool init();
    
    /**
     * @brief 更新控制器状态
     * 
     * @param sensor_data 传感器数据
     * @param motor_cmd 输出的电机命令
     */
    virtual void update(const openexo::SensorData& sensor_data, openexo::MotorCommand& motor_cmd);
    
    /**
     * @brief 设置控制器参数
     * 
     * @param params 控制器参数
     */
    virtual void setParameters(const openexo::ControllerParams& params);
    
    /**
     * @brief 获取控制器状态
     * 
     * @return 控制器状态
     */
    virtual openexo::ControllerState getState() const;
    
    /**
     * @brief 重置控制器
     */
    virtual void reset();

protected:
    openexo::ControllerState _state;      ///< 控制器状态
    openexo::ControllerParams _params;    ///< 控制器参数
    bool _initialized;           ///< 是否已初始化
    uint32_t _update_count;      ///< 更新计数
};

#endif // CONTROLLER_H
