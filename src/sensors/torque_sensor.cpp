/**
 * @file torque_sensor.cpp
 * 
 * @brief 扭矩传感器Linux实现，适配原Arduino TorqueSensor类
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "sensors/torque_sensor.h"
#include "arduino_compat.h"
#include <iostream>

TorqueSensor::TorqueSensor(unsigned int pin) : _pin(pin)
{
    _offset = 0.0f;
    _is_calibrated = false;
    
    _cal_start_time = 0;
    _cal_sum = 0.0f;
    _cal_count = 0;
    _last_do_calibration = false;
    
    std::cout << "TorqueSensor: 构造函数完成，引脚: " << _pin << std::endl;
}

TorqueSensor::~TorqueSensor()
{
    // 简化实现，无需清理外部ADC
}

bool TorqueSensor::calibrate(bool do_calibration)
{
    // 检测校准开始的上升沿
    if (do_calibration && !_last_do_calibration)
    {
        std::cout << "TorqueSensor::calibrate: 开始校准引脚 " << _pin << std::endl;
        _cal_start_time = millis();
        _cal_sum = 0.0f;
        _cal_count = 0;
        _is_calibrated = false;
    }
    
    if (do_calibration)
    {
        uint16_t delta = millis() - _cal_start_time;
        
        // 在校准时间窗口内
        if (delta < _cal_time)
        {
            // 累积读数
            uint16_t raw_reading = _read_raw();
            _cal_sum += raw_reading;
            _cal_count++;
            
            // 每100ms输出一次进度
            if (delta % 100 == 0)
            {
                std::cout << "TorqueSensor::calibrate: 校准进度 " 
                          << (delta * 100 / _cal_time) << "%" << std::endl;
            }
        }
        else
        {
            // 校准时间结束，计算偏移值
            if (_cal_count > 0)
            {
                float avg_raw = _cal_sum / _cal_count;
                _offset = _convert_to_torque(avg_raw);
                _is_calibrated = true;
                
                std::cout << "TorqueSensor::calibrate: 校准完成，引脚 " << _pin 
                          << ", 偏移值: " << _offset << " Nm" 
                          << ", 样本数: " << _cal_count << std::endl;
            }
            else
            {
                std::cerr << "TorqueSensor::calibrate: 校准失败，没有有效读数" << std::endl;
            }
            
            do_calibration = false;
        }
    }
    
    _last_do_calibration = do_calibration;
    return do_calibration;
}

float TorqueSensor::read()
{
    uint16_t raw_reading = _read_raw();
    float torque_value = _convert_to_torque(raw_reading);
    
    // 如果已校准，减去偏移值
    if (_is_calibrated)
    {
        torque_value -= _offset;
    }
    
    return torque_value;
}

float TorqueSensor::get_offset()
{
    return _offset;
}

uint16_t TorqueSensor::_read_raw()
{
    // 简化实现：直接使用Arduino兼容的analogRead
    return analogRead(_pin);
}

float TorqueSensor::_convert_to_torque(uint16_t raw_value)
{
    // 扭矩传感器的转换公式
    // 这里需要根据实际使用的扭矩传感器规格调整
    // 假设：
    // - ADC分辨率：12位 (0-4095)
    // - 参考电压：3.3V
    // - 扭矩传感器量程：±50 Nm
    // - 传感器输出：0.5V - 2.5V 对应 -50Nm 到 +50Nm
    
    const float ADC_MAX = 4095.0f;
    const float VREF = 3.3f;
    const float TORQUE_RANGE = 100.0f;  // ±50 Nm = 100 Nm总范围
    const float VOLTAGE_RANGE = 2.0f;   // 2.5V - 0.5V = 2.0V
    const float VOLTAGE_OFFSET = 0.5f;  // 0.5V对应-50Nm
    
    // 将ADC值转换为电压
    float voltage = (raw_value / ADC_MAX) * VREF;
    
    // 将电压转换为扭矩值
    float torque = ((voltage - VOLTAGE_OFFSET - VOLTAGE_RANGE/2) / VOLTAGE_RANGE) * TORQUE_RANGE;
    
    return torque;
}
