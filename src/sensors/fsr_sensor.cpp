/**
 * @file fsr_sensor.cpp
 *
 * @brief FSR传感器Linux实现，适配原Arduino FSR类
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#include "sensors/fsr_sensor.h"
#include "arduino_compat.h"
#include <algorithm>
#include <iostream>

// FSR类实现
FSR::FSR(int pin) : _pin(pin)
{
    _raw_reading = 0;
    _calibrated_reading = 0;
    
    _last_do_calibrate = false; 
    _start_time = 0;
    _calibration_min = 0;
    _calibration_max = 0;
    
    _state = false;
    _last_do_refinement = false;
    _step_count = 0;
    _calibration_refinement_min = 0;
    _calibration_refinement_max = 0;
    
    _ground_contact = false;
    
    #ifdef FSR_DEBUG
        std::cout << "FSR: 构造函数完成，引脚: " << _pin << std::endl;
    #endif
}

FSR::~FSR()
{
    // 简化实现，无需清理外部ADC
}

bool FSR::calibrate(bool do_calibrate)
{
    // 检查do_calibrate的上升沿并启动计时器
    if (do_calibrate > _last_do_calibrate)
    {
        #ifdef FSR_DEBUG
            std::cout << "FSR::calibrate: 开始校准引脚 " << _pin << std::endl;
        #endif
        
        _start_time = millis();

        // 设置最大值和最小值
        _calibration_max = _read_raw();
        _calibration_min = _calibration_max;
    }
    
    // 检查是否在时间窗口内需要进行校准
    uint16_t delta = millis() - _start_time;
    
    if((_cal_time >= delta) && do_calibrate)
    {
        #ifdef FSR_DEBUG
            std::cout << "FSR::calibrate: 继续校准引脚 " << _pin << std::endl;
        #endif

        uint16_t current_reading = _read_raw();

        // 跟踪最小值和最大值
        _calibration_max = std::max(_calibration_max, (float)current_reading);
        _calibration_min = std::min(_calibration_min, (float)current_reading);
    } 
    // 时间窗口结束，校准完成
    else if (do_calibrate)
    {
        #ifdef FSR_DEBUG
            std::cout << "FSR::calibrate: 校准完成，引脚 " << _pin 
                      << ", max: " << _calibration_max 
                      << ", min: " << _calibration_min << std::endl;
        #endif
        do_calibrate = false;
    }
        
    // 保存读数供下次使用
    _last_do_calibrate = do_calibrate;
    
    return do_calibrate;
}

bool FSR::refine_calibration(bool do_refinement)
{
    if (do_refinement)
    {
        // 检查do_refinement的上升沿
        if (do_refinement > _last_do_refinement)
        {
            _step_count = 0;
            
            // 将步骤最大最小值设置为中间值，这样初始值可能不会被使用
            _step_max = (_calibration_max + _calibration_min) / 2;
            _step_min = (_calibration_max + _calibration_min) / 2;

            // 重置用于平均的总和
            _step_max_sum = 0;
            _step_min_sum = 0;
        }
        
        // 读取当前值
        float current_reading = read();
        
        // 使用施密特触发器确定状态
        bool current_state = false;
        if (current_reading > (_calibration_min + (_calibration_max - _calibration_min) * _upper_threshold_percent_calibration_refinement))
        {
            current_state = true;
        }
        else if (current_reading < (_calibration_min + (_calibration_max - _calibration_min) * _lower_threshold_percent_calibration_refinement))
        {
            current_state = false;
        }
        else
        {
            current_state = _state;  // 保持当前状态
        }
        
        // 检查状态变化（新步骤）
        if (current_state && !_state)  // 上升沿
        {
            if (_step_count > 0)  // 不是第一步
            {
                _step_max_sum += _step_max;
                _step_min_sum += _step_min;
            }
            
            _step_count++;
            _step_max = current_reading;
            _step_min = current_reading;
        }
        
        // 更新当前步骤的最大最小值
        if (current_state)
        {
            _step_max = std::max(_step_max, (uint16_t)current_reading);
        }
        else
        {
            _step_min = std::min(_step_min, (uint16_t)current_reading);
        }
        
        _state = current_state;
        
        // 检查是否完成了所需的步数
        if (_step_count >= _num_steps)
        {
            // 添加最后一步
            _step_max_sum += _step_max;
            _step_min_sum += _step_min;
            
            // 计算平均值
            _calibration_refinement_max = (float)_step_max_sum / _num_steps;
            _calibration_refinement_min = (float)_step_min_sum / _num_steps;
            
            #ifdef FSR_DEBUG
                std::cout << "FSR::refine_calibration: 精细校准完成，引脚 " << _pin 
                          << ", refined_max: " << _calibration_refinement_max 
                          << ", refined_min: " << _calibration_refinement_min << std::endl;
            #endif
            
            do_refinement = false;
        }
    }
    
    _last_do_refinement = do_refinement;
    return do_refinement;
}

float FSR::read()
{
    _raw_reading = _read_raw();
    
    // 应用校准
    if (_calibration_refinement_max != _calibration_refinement_min)
    {
        // 使用精细校准
        _calibrated_reading = (_raw_reading - _calibration_refinement_min) / 
                             (_calibration_refinement_max - _calibration_refinement_min);
    }
    else if (_calibration_max != _calibration_min)
    {
        // 使用基本校准
        _calibrated_reading = (_raw_reading - _calibration_min) / 
                             (_calibration_max - _calibration_min);
    }
    else
    {
        // 没有校准，返回原始值
        _calibrated_reading = _raw_reading;
    }
    
    // 限制在0-1范围内
    _calibrated_reading = std::max(0.0f, std::min(1.0f, _calibrated_reading));
    
    // 计算地面接触状态
    _calc_ground_contact();
    
    return _calibrated_reading;
}

bool FSR::_calc_ground_contact()
{
    // 使用施密特触发器确定地面接触
    if (_calibrated_reading > _upper_threshold_percent_ground_contact)
    {
        _ground_contact = true;
    }
    else if (_calibrated_reading < _lower_threshold_percent_ground_contact)
    {
        _ground_contact = false;
    }
    // 否则保持当前状态
    
    return _ground_contact;
}

bool FSR::get_ground_contact()
{
    return _ground_contact;
}

void FSR::get_contact_thresholds(float &lower_threshold_percent_ground_contact, 
                                float &upper_threshold_percent_ground_contact)
{
    lower_threshold_percent_ground_contact = _lower_threshold_percent_ground_contact;
    upper_threshold_percent_ground_contact = _upper_threshold_percent_ground_contact;
}

void FSR::set_contact_thresholds(float lower_threshold_percent_ground_contact, 
                                float upper_threshold_percent_ground_contact)
{
    _lower_threshold_percent_ground_contact = lower_threshold_percent_ground_contact;
    _upper_threshold_percent_ground_contact = upper_threshold_percent_ground_contact;
}

uint16_t FSR::_read_raw()
{
    // 简化实现：直接使用Arduino兼容的analogRead
    return analogRead(_pin);
}

// FSR_Regressed类实现
FSR_Regressed::FSR_Regressed(int pin) : FSR(pin)
{
    // 继承FSR的所有初始化
    #ifdef FSR_DEBUG
        std::cout << "FSR_Regressed: 构造函数完成，引脚: " << _pin << std::endl;
    #endif
}

float FSR_Regressed::read()
{
    // 先调用基类的read方法获取校准后的读数
    float calibrated_value = FSR::read();
    
    // 应用回归方程
    // 这里使用Interlink FSR的回归方程
    // 根据实际使用的FSR型号，可能需要调整这个方程
    
    if (calibrated_value <= 0.0f)
    {
        return 0.0f;  // 没有力
    }
    
    // 简化的回归方程：将0-1的校准值转换为力值（牛顿）
    // 实际应用中需要根据具体的FSR特性调整
    float force_newtons = calibrated_value * calibrated_value * 100.0f;  // 平方关系，最大100N
    
    return force_newtons;
}

bool FSR_Regressed::calibrate(bool do_calibrate)
{
    // 使用基类的校准方法
    return FSR::calibrate(do_calibrate);
}

bool FSR_Regressed::refine_calibration(bool do_refinement)
{
    // 使用基类的精细校准方法
    return FSR::refine_calibration(do_refinement);
}

bool FSR_Regressed::get_ground_contact()
{
    // 使用基类的地面接触检测
    return FSR::get_ground_contact();
}

void FSR_Regressed::get_contact_thresholds(float &lower_threshold_percent_ground_contact, 
                                          float &upper_threshold_percent_ground_contact)
{
    FSR::get_contact_thresholds(lower_threshold_percent_ground_contact, upper_threshold_percent_ground_contact);
}

void FSR_Regressed::set_contact_thresholds(float lower_threshold_percent_ground_contact, 
                                          float upper_threshold_percent_ground_contact)
{
    FSR::set_contact_thresholds(lower_threshold_percent_ground_contact, upper_threshold_percent_ground_contact);
}
