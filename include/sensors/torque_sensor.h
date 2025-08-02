/**
 * @file torque_sensor.h
 * 
 * @brief 扭矩传感器接口定义，兼容原Arduino TorqueSensor类
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef TORQUE_SENSOR_H
#define TORQUE_SENSOR_H

#include <stdint.h>
#include "sensors/adc_mcp3008.h"

/**
 * @brief 扭矩传感器类，用于与扭矩传感器接口
 */
class TorqueSensor
{
public:
    TorqueSensor(unsigned int pin);
    ~TorqueSensor();
    
    /**
     * @brief 执行校准，当do_calibration为true时进行校准，校准完成后返回false
     * 在静止站立时获取读数的平均值
     * 
     * @param do_calibration 是否应该进行校准
     * @return 如果校准完成返回false
     */
    bool calibrate(bool do_calibration);
    
    /**
     * @brief 读取引脚并返回校准后的值
     * 
     * @return 校准后的扭矩读数
     */
    float read();
    
    /**
     * @brief 读取引脚并返回偏移值
     * 
     * @return 扭矩校准偏移
     */
    float get_offset();

private:
    unsigned int _pin;           ///< 传感器连接的引脚
    float _offset;               ///< 校准偏移值
    bool _is_calibrated;         ///< 是否已校准
    
    // 校准相关
    static const uint16_t _cal_time = 3000;  ///< 校准时间（毫秒）
    uint16_t _cal_start_time;    ///< 校准开始时间
    float _cal_sum;              ///< 校准期间的读数总和
    uint16_t _cal_count;         ///< 校准期间的读数次数
    bool _last_do_calibration;   ///< 上次校准状态，用于检测上升沿
    
    // ADC接口（简化实现，使用Arduino兼容层）
    // MCP3008* _adc;              ///< 外部ADC接口（已移除）
    
    /**
     * @brief 读取原始ADC值
     * 
     * @return 原始ADC读数
     */
    uint16_t _read_raw();
    
    /**
     * @brief 将ADC读数转换为扭矩值
     * 
     * @param raw_value 原始ADC值
     * @return 扭矩值（单位：Nm）
     */
    float _convert_to_torque(uint16_t raw_value);
};

#endif // TORQUE_SENSOR_H
