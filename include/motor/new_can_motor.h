/**
 * @file new_can_motor.h
 * 
 * @brief 新型CAN电机控制接口定义
 * 基于motor_doc.md中的协议规范
 * 
 * @author OpenExo移植项目
 * @date 2024
 */

#ifndef NEW_CAN_MOTOR_H
#define NEW_CAN_MOTOR_H

#include "common/types.h"
#include "hal/can_hal.h"
#include <stdint.h>

namespace openexo {

/**
 * @brief 新型CAN电机控制模式
 */
enum class NewMotorMode : uint8_t {
    OPEN_LOOP = 0x00,       ///< 开环模式
    CURRENT_LOOP = 0x01,    ///< 电流环模式
    VELOCITY_LOOP = 0x02,   ///< 速度环模式  
    POSITION_LOOP = 0x03,   ///< 位置环模式
    DISABLE_MOTOR = 0x09,   ///< 失能电机
    ENABLE_MOTOR = 0x0A     ///< 使能电机
};

/**
 * @brief 反馈方式
 */
enum class FeedbackMode : uint8_t {
    QUERY = 0x80,           ///< 查询方式
    ACTIVE_1MS = 0x01,      ///< 主动上报1ms
    ACTIVE_10MS = 0x0A,     ///< 主动上报10ms
    ACTIVE_50MS = 0x32,     ///< 主动上报50ms
    ACTIVE_64MS = 0x40,     ///< 主动上报64ms
    ACTIVE_127MS = 0x7F     ///< 主动上报127ms
};

/**
 * @brief 查询内容类型
 */
enum class QueryType : uint8_t {
    VELOCITY = 0x01,        ///< 速度
    TEMPERATURE = 0x03,     ///< 温度
    POSITION = 0x04,        ///< 位置
    FAULT_CODE = 0x05       ///< 故障码
};

/**
 * @brief 新型CAN电机控制类
 */
class NewCANMotor
{
public:
    NewCANMotor(int motor_id, openexo::hal::CAN_HAL* can_interface);
    virtual ~NewCANMotor();
    
    /**
     * @brief 初始化电机
     * 
     * @return 初始化是否成功
     */
    bool init();
    
    /**
     * @brief 设置电机控制模式
     * 
     * @param mode 控制模式
     * @return 设置是否成功
     */
    bool setMode(NewMotorMode mode);
    
    /**
     * @brief 设置反馈方式
     * 
     * @param feedback_mode 反馈模式
     * @return 设置是否成功
     */
    bool setFeedbackMode(FeedbackMode feedback_mode);
    
    /**
     * @brief 设置电流环目标值
     * 
     * @param current 目标电流 (A) 范围: ±33A
     */
    void setTargetCurrent(float current);
    
    /**
     * @brief 设置速度环目标值
     * 
     * @param velocity 目标速度 (RPM) 范围: ±210RPM
     */
    void setTargetVelocity(float velocity);
    
    /**
     * @brief 设置位置环目标值
     * 
     * @param position 目标位置 (度) 范围: 0~360°
     */
    void setTargetPosition(float position);
    
    /**
     * @brief 获取当前电流
     * 
     * @return 当前电流 (A)
     */
    float getCurrentCurrent() const;
    
    /**
     * @brief 获取当前速度
     * 
     * @return 当前速度 (RPM)
     */
    float getCurrentVelocity() const;
    
    /**
     * @brief 获取当前位置
     * 
     * @return 当前位置 (度)
     */
    float getCurrentPosition() const;
    
    /**
     * @brief 获取电机温度
     * 
     * @return 电机温度 (°C)
     */
    float getTemperature() const;
    
    /**
     * @brief 获取故障码
     * 
     * @return 故障码
     */
    uint16_t getFaultCode() const;
    
    /**
     * @brief 查询电机状态
     * 
     * @param query_types 要查询的内容类型数组
     * @param count 查询类型数量
     * @param custom_id 自定义标识符
     * @return 查询是否成功
     */
    bool queryStatus(const QueryType* query_types, int count, uint8_t custom_id = 0xAA);
    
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
    
    /**
     * @brief 获取当前控制模式
     * 
     * @return 当前控制模式
     */
    NewMotorMode getCurrentMode() const { return _current_mode; }
    
    /**
     * @brief 设置查询间隔（仅在查询模式下有效）
     * 
     * @param interval_updates 查询间隔（update调用次数）
     */
    void setQueryInterval(uint32_t interval_updates);
    
    /**
     * @brief 设置期望的反馈采样率
     * 
     * @param rate_hz 反馈采样率 (Hz)
     */
    void setFeedbackRate(uint32_t rate_hz);
    
    /**
     * @brief 获取当前查询间隔
     * 
     * @return 查询间隔（update调用次数）
     */
    uint32_t getQueryInterval() const { return _query_interval; }
    
    /**
     * @brief 获取当前反馈采样率
     * 
     * @return 反馈采样率 (Hz)
     */
    uint32_t getFeedbackRate() const { return _feedback_rate_hz; }

private:
    int _motor_id;                          ///< 电机ID (1-8)
    openexo::hal::CAN_HAL* _can_interface;  ///< CAN接口
    openexo::MotorStatus _state;            ///< 电机状态
    NewMotorMode _current_mode;             ///< 当前控制模式
    FeedbackMode _feedback_mode;            ///< 反馈模式
    
    // 控制目标值
    float _target_current;      ///< 目标电流 (A)
    float _target_velocity;     ///< 目标速度 (RPM)
    float _target_position;     ///< 目标位置 (度)
    
    // 反馈值
    float _current_current;     ///< 当前电流 (A)
    float _current_velocity;    ///< 当前速度 (RPM)
    float _current_position;    ///< 当前位置 (度)
    float _temperature;         ///< 电机温度 (°C)
    uint16_t _fault_code;       ///< 故障码
    
    bool _enabled;              ///< 是否启用
    bool _initialized;          ///< 是否已初始化
    uint32_t _update_count;     ///< 更新计数
    
    // 频率控制参数
    uint32_t _query_interval;   ///< 查询间隔（update调用次数）
    uint32_t _feedback_rate_hz; ///< 期望的反馈采样率 (Hz)
    
    // 协议常量
    static const uint32_t CAN_ID_MOTOR_1_4 = 0x32;     ///< 控制电机1-4的CAN ID
    static const uint32_t CAN_ID_MOTOR_5_8 = 0x33;     ///< 控制电机5-8的CAN ID
    static const uint32_t CAN_ID_SET_MODE = 0x105;     ///< 设置模式CAN ID
    static const uint32_t CAN_ID_SET_FEEDBACK = 0x106; ///< 设置反馈CAN ID
    static const uint32_t CAN_ID_QUERY = 0x107;        ///< 查询CAN ID
    static const uint32_t CAN_ID_SET_ID = 0x108;       ///< 设置ID的CAN ID
    
    // 数据转换范围
    static const float CURRENT_RANGE;      ///< 电流范围 ±33A
    static const float VELOCITY_RANGE;     ///< 速度范围 ±210RPM
    static const float POSITION_RANGE;     ///< 位置范围 0~360°
    static const int16_t DATA_MAX;         ///< 数据最大值 32767
    static const int16_t DATA_MIN;         ///< 数据最小值 -32767
    static const uint16_t POS_DATA_MAX;    ///< 位置数据最大值 32767
    
    /**
     * @brief 发送控制命令
     * 
     * @param value 控制值
     */
    void _sendControlCommand(int16_t value);
    
    /**
     * @brief 发送模式设置命令
     * 
     * @param mode 控制模式
     */
    void _sendModeCommand(NewMotorMode mode);
    
    /**
     * @brief 发送反馈设置命令
     * 
     * @param feedback_mode 反馈模式
     */
    void _sendFeedbackCommand(FeedbackMode feedback_mode);
    
    /**
     * @brief 处理接收到的CAN消息
     * 
     * @param msg CAN消息
     */
    void _processCANMessage(const openexo::hal::CANMessage& msg);
    
    /**
     * @brief 将电流值转换为CAN数据
     * 
     * @param current 电流值 (A)
     * @return CAN数据
     */
    int16_t _currentToCANData(float current);
    
    /**
     * @brief 将速度值转换为CAN数据
     * 
     * @param velocity 速度值 (RPM)
     * @return CAN数据
     */
    int16_t _velocityToCANData(float velocity);
    
    /**
     * @brief 将位置值转换为CAN数据
     * 
     * @param position 位置值 (度)
     * @return CAN数据
     */
    uint16_t _positionToCANData(float position);
    
    /**
     * @brief 将CAN数据转换为电流值
     * 
     * @param can_data CAN数据
     * @return 电流值 (A)
     */
    float _canDataToCurrent(int16_t can_data);
    
    /**
     * @brief 将CAN数据转换为速度值
     * 
     * @param can_data CAN数据
     * @return 速度值 (RPM)
     */
    float _canDataToVelocity(int16_t can_data);
    
    /**
     * @brief 将CAN数据转换为位置值
     * 
     * @param can_data CAN数据
     * @return 位置值 (度)
     */
    float _canDataToPosition(uint16_t can_data);
    
    /**
     * @brief 获取控制CAN ID
     * 
     * @return 控制CAN ID
     */
    uint32_t _getControlCANID() const;
    
    /**
     * @brief 获取电机在数据帧中的字节偏移
     * 
     * @return 字节偏移 (0, 2, 4, 6)
     */
    int _getMotorByteOffset() const;
};

} // namespace openexo

#endif // NEW_CAN_MOTOR_H
