#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

#include <cstdint>
#include <vector>
#include <string>
#include <memory>
#include <functional>

namespace openexo {

// 基础数据类型
using float32_t = float;
using float64_t = double;

// 传感器数据结构
struct IMUData {
    float32_t roll;
    float32_t pitch;
    float32_t yaw;
    float32_t accel_x;
    float32_t accel_y;
    float32_t accel_z;
    float32_t gyro_x;
    float32_t gyro_y;
    float32_t gyro_z;
    uint64_t timestamp;
};

struct FSRData {
    float32_t left_heel;
    float32_t left_toe;
    float32_t right_heel;
    float32_t right_toe;
    uint64_t timestamp;
};

struct TorqueData {
    float32_t left_hip;
    float32_t left_knee;
    float32_t left_ankle;
    float32_t right_hip;
    float32_t right_knee;
    float32_t right_ankle;
    uint64_t timestamp;
};

// 传感器数据结构
struct SensorData {
    // IMU数据
    float32_t accel_x, accel_y, accel_z;
    float32_t gyro_x, gyro_y, gyro_z;
    float32_t mag_x, mag_y, mag_z;
    
    // FSR数据
    float32_t left_fsr, right_fsr;
    
    // 扭矩传感器数据
    float32_t left_torque, right_torque;
    
    uint64_t timestamp;
};

// 电机数据结构
struct MotorCommand {
    uint32_t motor_id;
    float32_t torque;
    float32_t position;
    float32_t velocity;
    uint8_t control_mode;
    
    // 控制器需要的额外字段
    float32_t left_hip_torque = 0.0f;
    float32_t left_knee_torque = 0.0f;
    float32_t left_ankle_torque = 0.0f;
    float32_t right_hip_torque = 0.0f;
    float32_t right_knee_torque = 0.0f;
    float32_t right_ankle_torque = 0.0f;
    uint64_t timestamp = 0;
};

struct MotorStatus {
    uint32_t motor_id;
    float32_t current_position;
    float32_t current_velocity;
    float32_t current_torque;
    uint8_t status_flags;
    uint64_t timestamp;
    
    // CAN电机模块需要的额外字段
    bool is_enabled = false;        ///< 是否启用
    float32_t target_torque = 0.0f; ///< 目标扭矩
    float32_t position = 0.0f;      ///< 位置（别名）
    float32_t velocity = 0.0f;      ///< 速度（别名）
    uint8_t error_code = 0;         ///< 错误代码
};

// 关节数据结构
enum class JointTypeEnum {
    HIP = 0,
    KNEE = 1,
    ANKLE = 2,
    ELBOW = 3
};

enum class SideEnum {
    LEFT = 0,
    RIGHT = 1
};

// 为了兼容性，提供类型别名
using JointType = JointTypeEnum;
using SideType = SideEnum;

struct JointState {
    JointTypeEnum joint;
    SideEnum side;
    float32_t angle;
    float32_t velocity;
    float32_t torque;
    float32_t target_torque;
    uint64_t timestamp;
    int joint_id;
    bool is_enabled;
};

// 关节数据结构（用于更新关节状态）
struct JointData {
    IMUData imu_data;           ///< IMU数据
    float32_t torque_sensor;    ///< 扭矩传感器数据
    float32_t torque_sensor_value;  ///< 扭矩传感器值（兼容字段）
    float32_t angle;            ///< 关节角度
    float32_t velocity;         ///< 关节角速度
    uint64_t timestamp;
};

// 侧面数据结构
struct SideData {
    JointData hip_data;         ///< 髋关节数据
    JointData knee_data;        ///< 膝关节数据
    JointData ankle_data;       ///< 踝关节数据
    uint64_t timestamp;
};

// 侧面状态结构
struct SideState {
    SideEnum side;
    JointState hip_state;       ///< 髋关节状态
    JointState knee_state;      ///< 膝关节状态
    JointState ankle_state;     ///< 踝关节状态
    bool is_enabled;
    uint64_t timestamp;
    int side_id;
};

// 控制器状态枚举
enum class ControllerMode {
    IDLE = 0,
    CALIBRATING = 1,
    RUNNING = 2,
    ERROR = 3,
    EMERGENCY_STOP = 4
};

// 控制器状态结构体
struct ControllerState {
    ControllerMode mode = ControllerMode::IDLE;
    int error_code = 0;
    uint64_t last_update_time = 0;
    bool enabled = false;
};

// 控制器模式常量（兼容原Arduino代码）
const int CONTROLLER_MODE_STANDBY = 0;
const int CONTROLLER_MODE_ACTIVE = 1;
const int CONTROLLER_MODE_CALIBRATION = 2;

// 控制器参数结构
struct ControllerParams {
    float32_t kp = 1.0f;           ///< 比例增益
    float32_t ki = 0.0f;           ///< 积分增益
    float32_t kd = 0.0f;           ///< 微分增益
    float32_t max_torque = 50.0f;  ///< 最大扭矩
    float32_t min_torque = -50.0f; ///< 最小扭矩
    int mode = CONTROLLER_MODE_STANDBY; ///< 控制器模式
    bool enabled = false;          ///< 是否启用
};

// 错误代码
enum class ErrorCode {
    NO_ERROR = 0,
    SENSOR_ERROR = 1,
    MOTOR_ERROR = 2,
    COMMUNICATION_ERROR = 3,
    CALIBRATION_ERROR = 4,
    SAFETY_ERROR = 5
};

// 配置结构
struct ExoConfig {
    std::string board_name;
    uint8_t board_version;
    uint8_t battery_type;
    std::string exo_name;
    SideEnum exo_side;
    
    // 关节配置
    bool hip_enabled;
    bool knee_enabled;
    bool ankle_enabled;
    bool elbow_enabled;
    
    // 传感器配置
    bool use_hip_torque_sensor;
    bool use_knee_torque_sensor;
    bool use_ankle_torque_sensor;
    bool use_elbow_torque_sensor;
    
    // 电机配置
    bool flip_hip_motor_dir;
    bool flip_knee_motor_dir;
    bool flip_ankle_motor_dir;
    bool flip_elbow_motor_dir;
    
    // 控制频率
    float32_t control_frequency;
    float32_t communication_frequency;
};

// 系统状态
struct SystemStatus {
    ControllerState state;
    ErrorCode last_error;
    uint32_t uptime_seconds;
    float32_t cpu_usage;
    float32_t memory_usage;
    float32_t battery_voltage;
    bool ble_connected;
    uint64_t timestamp;
};

// 回调函数类型
using SensorCallback = std::function<void(const IMUData&)>;
using MotorCallback = std::function<void(const MotorStatus&)>;
using ErrorCallback = std::function<void(ErrorCode, const std::string&)>;

} // namespace openexo

#endif // COMMON_TYPES_H
