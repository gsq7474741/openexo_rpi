/**
 * @file fsr_sensor.h
 *
 * @brief FSR传感器接口定义，兼容原Arduino FSR类
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef FSR_SENSOR_H
#define FSR_SENSOR_H

#include <stdint.h>

// 调试开关
// #define FSR_DEBUG 1

/**
 * @brief FSR传感器类，处理原始（非回归）FSR信号
 */
class FSR
{
public:
    FSR(int pin);
    virtual ~FSR();
    
    /**
     * @brief 基于时间的初始校准，找到信号的大致范围
     * 人员应该在行走
     * 这些值将用于跟踪校准精细化的转换次数
     * 
     * @param do_calibrate 是否激活校准
     * @return 校准是否继续
     */
    bool calibrate(bool do_calibrate);
    
    /**
     * @brief 基于多步平均的校准精细化
     * 人员应该在行走
     * 通过在设定步数的低到高转换中找到最大值和最小值来精细化校准
     * 
     * @param do_refinement 是否激活精细化
     * @return 精细化是否继续
     */
    bool refine_calibration(bool do_refinement);
    
    /**
     * @brief 读取传感器并应用校准
     * 如果精细化未完成，返回常规校准
     * 如果常规校准未完成，返回原始值
     * 
     * @return 传感器读数
     */
    virtual float read();
    
    /**
     * @brief 使用施密特触发器确定传感器是否与地面接触
     * 
     * @return FSR是否与地面接触
     */
    bool get_ground_contact();
    
    /**
     * @brief 获取施密特触发器的阈值
     * 
     * @param lower_threshold_percent_ground_contact 下阈值
     * @param upper_threshold_percent_ground_contact 上阈值
     */
    void get_contact_thresholds(float &lower_threshold_percent_ground_contact, 
                               float &upper_threshold_percent_ground_contact);
    
    /**
     * @brief 设置施密特触发器的阈值
     * 
     * @param lower_threshold_percent_ground_contact 下阈值
     * @param upper_threshold_percent_ground_contact 上阈值
     */
    void set_contact_thresholds(float lower_threshold_percent_ground_contact, 
                               float upper_threshold_percent_ground_contact);

protected:
    // 传感器读数存储
    float _raw_reading;          ///< 当前原始传感器读数
    float _calibrated_reading;   ///< 应用校准后的传感器读数
    int _pin;                    ///< 传感器连接的引脚
    
    // 用于校准
    static const uint16_t _cal_time = 5000;  ///< 初始校准时间
    uint16_t _start_time;        ///< 校准开始时间
    bool _last_do_calibrate;     ///< 用于检测校准上升沿
    float _calibration_min;      ///< 时间段内的最小值
    float _calibration_max;      ///< 时间段内的最大值
    
    // 用于校准精细化
    static const uint8_t _num_steps = 7;  ///< 校准精细化的步数
    static constexpr float _lower_threshold_percent_calibration_refinement = 0.33f;
    static constexpr float _upper_threshold_percent_calibration_refinement = 0.66f;
    bool _state;                 ///< 施密特触发器的信号高/低状态
    bool _last_do_refinement;    ///< 用于跟踪精细化上升沿
    unsigned int _step_max_sum;  ///< 每步最大值的累计和
    uint16_t _step_max;          ///< 当前步的最大值
    unsigned int _step_min_sum;  ///< 每步最小值的累计和
    uint16_t _step_min;          ///< 当前步的最小值
    uint8_t _step_count;         ///< 步数计数
    float _calibration_refinement_min;  ///< 精细化最小值
    float _calibration_refinement_max;  ///< 精细化最大值
    
    // 用于地面接触检测
    bool _ground_contact;        ///< FSR是否与地面接触
    float _lower_threshold_percent_ground_contact = 0.15f;  ///< 下阈值
    float _upper_threshold_percent_ground_contact = 0.25f;  ///< 上阈值
    
    // ADC接口（简化实现，使用Arduino兼容层）
    // MCP3008* _adc;              ///< 外部ADC接口（已移除）
    
    /**
     * @brief 计算FSR是否与地面接触（基于施密特触发器）
     * 在read()中调用
     * 
     * @return 传感器是否与地面接触
     */
    bool _calc_ground_contact();
    
    /**
     * @brief 读取原始ADC值
     * 
     * @return 原始ADC读数
     */
    uint16_t _read_raw();
};

/**
 * @brief 处理回归FSR信号的类
 * 用于PJMC控制器，依赖于使用的FSR类型
 * 当前回归方程适用于：Interlink FSR
 */
class FSR_Regressed : public FSR
{
public:
    FSR_Regressed(int pin);
    
    /**
     * @brief 基于时间的初始校准
     * 
     * @param do_calibrate 是否激活校准
     * @return 校准是否继续
     */
    bool calibrate(bool do_calibrate);
    
    /**
     * @brief 校准精细化
     * 
     * @param do_refinement 是否激活精细化
     * @return 精细化是否继续
     */
    bool refine_calibration(bool do_refinement);
    
    /**
     * @brief 读取传感器并应用校准和回归
     * 
     * @return 回归后的传感器读数（力值）
     */
    float read() override;
    
    /**
     * @brief 获取地面接触状态
     * 
     * @return FSR是否与地面接触
     */
    bool get_ground_contact();
    
    /**
     * @brief 获取接触阈值
     */
    void get_contact_thresholds(float &lower_threshold_percent_ground_contact, 
                               float &upper_threshold_percent_ground_contact);
    
    /**
     * @brief 设置接触阈值
     */
    void set_contact_thresholds(float lower_threshold_percent_ground_contact, 
                               float upper_threshold_percent_ground_contact);
};

#endif // FSR_SENSOR_H
