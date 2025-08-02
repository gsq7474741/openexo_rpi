/**
 * @file motor_calibration.cpp
 * @brief 电机标定程序
 * 
 * 用于标定电机的死区、零漂、线性段等参数
 * 解决电流环跳变和控制精度问题
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <thread>
#include <cmath>
#include <iomanip>
#include "../include/motor/new_can_motor.h"
#include "../include/hal/can_hal.h"

using namespace openexo;
using namespace openexo::hal;

struct CalibrationData {
    float target_current;
    float actual_current;
    float actual_velocity;
    float actual_position;
    std::chrono::milliseconds timestamp;
};

class MotorCalibrator {
private:
    NewCANMotor* motor;
    CAN_HAL* can_hal;
    std::vector<CalibrationData> calibration_data;
    int motor_id;
    
public:
    MotorCalibrator(int motor_id = 1) : motor_id(motor_id) {
        can_hal = new CAN_HAL();
        motor = nullptr;
    }
    
    ~MotorCalibrator() {
        cleanup();
    }
    
    bool initialize() {
        std::cout << "=== 电机标定程序 ===" << std::endl;
        std::cout << "电机ID: " << motor_id << std::endl;
        std::cout << "标定目标: 死区、零漂、线性段分析" << std::endl;
        std::cout << std::endl;
        
        // 初始化CAN接口
        if (!can_hal->init("can0", 500000)) {
            std::cerr << "CAN接口初始化失败！" << std::endl;
            return false;
        }
        
        // 创建电机对象
        motor = new NewCANMotor(motor_id, can_hal);
        
        // 初始化电机
        if (!motor->init()) {
            std::cerr << "电机初始化失败！" << std::endl;
            return false;
        }
        
        // 设置电流环模式
        motor->setMode(NewMotorMode::CURRENT_LOOP);
        motor->setFeedbackMode(FeedbackMode::ACTIVE_10MS);
        motor->setEnabled(true);
        
        std::cout << "电机初始化完成，开始标定..." << std::endl;
        return true;
    }
    
    /**
     * @brief 死区标定
     * 测试小电流下的响应，找出死区范围
     */
    void calibrateDeadZone() {
        std::cout << "\n=== 死区标定 ===" << std::endl;
        std::cout << "测试范围: ±0.1A, 步长: 0.005A" << std::endl;
        std::cout << "目标电流(A) | 实际电流(A) | 实际速度(RPM) | 状态" << std::endl;
        std::cout << "------------|------------|--------------|------" << std::endl;
        
        calibration_data.clear();
        
        // 测试小电流范围 -0.1A 到 +0.1A
        for (float target = -0.1f; target <= 0.1f; target += 0.005f) {
            motor->setTargetCurrent(target);
            
            // 等待稳定
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            
            // 采集数据
            for (int i = 0; i < 10; i++) {
                motor->update();
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            
            CalibrationData data;
            data.target_current = target;
            data.actual_current = motor->getCurrentCurrent();
            data.actual_velocity = motor->getCurrentVelocity();
            data.actual_position = motor->getCurrentPosition();
            data.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch());
            
            calibration_data.push_back(data);
            
            // 判断是否在死区内
            bool in_dead_zone = (std::abs(data.actual_velocity) < 5.0f && std::abs(target) > 0.01f);
            
            std::cout << std::fixed << std::setprecision(3) 
                      << std::setw(11) << target << " | "
                      << std::setw(10) << data.actual_current << " | "
                      << std::setw(12) << data.actual_velocity << " | "
                      << (in_dead_zone ? "死区" : "正常") << std::endl;
        }
        
        analyzeDeadZone();
    }
    
    /**
     * @brief 线性段标定
     * 测试较大电流下的线性响应
     */
    void calibrateLinearRange() {
        std::cout << "\n=== 线性段标定 ===" << std::endl;
        std::cout << "测试范围: ±1.0A, 步长: 0.05A" << std::endl;
        std::cout << "目标电流(A) | 实际电流(A) | 实际速度(RPM) | 线性度" << std::endl;
        std::cout << "------------|------------|--------------|--------" << std::endl;
        
        std::vector<CalibrationData> linear_data;
        
        // 测试线性范围 -1.0A 到 +1.0A
        for (float target = -1.0f; target <= 1.0f; target += 0.05f) {
            motor->setTargetCurrent(target);
            
            // 等待稳定
            std::this_thread::sleep_for(std::chrono::milliseconds(800));
            
            // 采集数据
            for (int i = 0; i < 20; i++) {
                motor->update();
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            
            CalibrationData data;
            data.target_current = target;
            data.actual_current = motor->getCurrentCurrent();
            data.actual_velocity = motor->getCurrentVelocity();
            data.actual_position = motor->getCurrentPosition();
            data.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch());
            
            linear_data.push_back(data);
            
            // 计算线性度（简化版）
            float expected_velocity = target * 200.0f; // 假设比例系数
            float linearity = std::abs(data.actual_velocity - expected_velocity) / std::max(std::abs(expected_velocity), 1.0f);
            
            std::cout << std::fixed << std::setprecision(3) 
                      << std::setw(11) << target << " | "
                      << std::setw(10) << data.actual_current << " | "
                      << std::setw(12) << data.actual_velocity << " | "
                      << std::setprecision(1) << linearity * 100 << "%" << std::endl;
        }
        
        analyzeLinearRange(linear_data);
    }
    
    /**
     * @brief 零漂标定
     * 测试零电流下的漂移情况
     */
    void calibrateZeroDrift() {
        std::cout << "\n=== 零漂标定 ===" << std::endl;
        std::cout << "测试时长: 10秒，采样频率: 20Hz" << std::endl;
        std::cout << "时间(s) | 实际电流(A) | 实际速度(RPM) | 位置漂移(°)" << std::endl;
        std::cout << "--------|------------|--------------|------------" << std::endl;
        
        motor->setTargetCurrent(0.0f);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        
        auto start_time = std::chrono::steady_clock::now();
        float initial_position = motor->getCurrentPosition();
        
        std::vector<CalibrationData> drift_data;
        
        for (int i = 0; i < 200; i++) { // 10秒 * 20Hz
            motor->update();
            
            auto current_time = std::chrono::steady_clock::now();
            float elapsed_s = std::chrono::duration<float>(current_time - start_time).count();
            
            CalibrationData data;
            data.target_current = 0.0f;
            data.actual_current = motor->getCurrentCurrent();
            data.actual_velocity = motor->getCurrentVelocity();
            data.actual_position = motor->getCurrentPosition();
            data.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time.time_since_epoch());
            
            drift_data.push_back(data);
            
            if (i % 20 == 0) { // 每秒输出一次
                float position_drift = data.actual_position - initial_position;
                std::cout << std::fixed << std::setprecision(1) 
                          << std::setw(7) << elapsed_s << " | "
                          << std::setprecision(3) << std::setw(10) << data.actual_current << " | "
                          << std::setprecision(1) << std::setw(12) << data.actual_velocity << " | "
                          << std::setprecision(2) << std::setw(10) << position_drift << std::endl;
            }
            
            std::this_thread::sleep_for(std::chrono::milliseconds(50)); // 20Hz
        }
        
        analyzeZeroDrift(drift_data);
    }
    
    /**
     * @brief 响应时间标定
     * 测试电流阶跃响应
     */
    void calibrateResponseTime() {
        std::cout << "\n=== 响应时间标定 ===" << std::endl;
        std::cout << "阶跃信号: 0A -> 0.5A -> 0A" << std::endl;
        
        motor->setTargetCurrent(0.0f);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        
        auto start_time = std::chrono::steady_clock::now();
        std::vector<CalibrationData> response_data;
        
        // 记录阶跃响应
        for (int i = 0; i < 500; i++) { // 5秒，100Hz采样
            auto current_time = std::chrono::steady_clock::now();
            float elapsed_ms = std::chrono::duration<float, std::milli>(current_time - start_time).count();
            
            // 阶跃信号
            if (elapsed_ms > 1000 && elapsed_ms < 3000) {
                motor->setTargetCurrent(0.5f);
            } else {
                motor->setTargetCurrent(0.0f);
            }
            
            motor->update();
            
            CalibrationData data;
            data.target_current = (elapsed_ms > 1000 && elapsed_ms < 3000) ? 0.5f : 0.0f;
            data.actual_current = motor->getCurrentCurrent();
            data.actual_velocity = motor->getCurrentVelocity();
            data.actual_position = motor->getCurrentPosition();
            data.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time.time_since_epoch());
            
            response_data.push_back(data);
            
            std::this_thread::sleep_for(std::chrono::milliseconds(10)); // 100Hz
        }
        
        analyzeResponseTime(response_data);
    }
    
    /**
     * @brief 保存标定数据
     */
    void saveCalibrationData(const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            std::cerr << "无法创建文件: " << filename << std::endl;
            return;
        }
        
        file << "timestamp,target_current,actual_current,actual_velocity,actual_position\n";
        for (const auto& data : calibration_data) {
            file << data.timestamp.count() << ","
                 << data.target_current << ","
                 << data.actual_current << ","
                 << data.actual_velocity << ","
                 << data.actual_position << "\n";
        }
        
        file.close();
        std::cout << "标定数据已保存到: " << filename << std::endl;
    }
    
    void cleanup() {
        if (motor) {
            motor->setEnabled(false);
            delete motor;
            motor = nullptr;
        }
        
        if (can_hal) {
            can_hal->close();
            delete can_hal;
            can_hal = nullptr;
        }
    }

private:
    void analyzeDeadZone() {
        std::cout << "\n--- 死区分析结果 ---" << std::endl;
        
        float positive_dead_zone = 0.0f;
        float negative_dead_zone = 0.0f;
        
        // 寻找正向死区
        for (const auto& data : calibration_data) {
            if (data.target_current > 0 && std::abs(data.actual_velocity) < 5.0f) {
                positive_dead_zone = std::max(positive_dead_zone, data.target_current);
            }
        }
        
        // 寻找负向死区
        for (const auto& data : calibration_data) {
            if (data.target_current < 0 && std::abs(data.actual_velocity) < 5.0f) {
                negative_dead_zone = std::min(negative_dead_zone, data.target_current);
            }
        }
        
        std::cout << "正向死区: 0 ~ " << positive_dead_zone << "A" << std::endl;
        std::cout << "负向死区: " << negative_dead_zone << " ~ 0A" << std::endl;
        std::cout << "建议死区补偿: ±" << std::max(positive_dead_zone, std::abs(negative_dead_zone)) << "A" << std::endl;
    }
    
    void analyzeLinearRange(const std::vector<CalibrationData>& data) {
        std::cout << "\n--- 线性段分析结果 ---" << std::endl;
        
        // 简化的线性度分析
        float linear_coefficient = 0.0f;
        
        // 计算平均线性系数
        int valid_points = 0;
        for (const auto& point : data) {
            if (std::abs(point.target_current) > 0.1f) {
                linear_coefficient += point.actual_velocity / point.target_current;
                valid_points++;
            }
        }
        
        if (valid_points > 0) {
            linear_coefficient /= valid_points;
        }
        
        std::cout << "线性系数: " << linear_coefficient << " RPM/A" << std::endl;
        std::cout << "线性范围: ±1.0A" << std::endl;
        std::cout << "建议PID参数调整基于线性系数" << std::endl;
    }
    
    void analyzeZeroDrift(const std::vector<CalibrationData>& data) {
        std::cout << "\n--- 零漂分析结果 ---" << std::endl;
        
        float avg_current = 0.0f;
        float avg_velocity = 0.0f;
        float max_current_drift = 0.0f;
        float max_velocity_drift = 0.0f;
        
        for (const auto& point : data) {
            avg_current += point.actual_current;
            avg_velocity += point.actual_velocity;
            max_current_drift = std::max(max_current_drift, std::abs(point.actual_current));
            max_velocity_drift = std::max(max_velocity_drift, std::abs(point.actual_velocity));
        }
        
        avg_current /= data.size();
        avg_velocity /= data.size();
        
        std::cout << "平均电流漂移: " << avg_current << "A" << std::endl;
        std::cout << "平均速度漂移: " << avg_velocity << "RPM" << std::endl;
        std::cout << "最大电流漂移: " << max_current_drift << "A" << std::endl;
        std::cout << "最大速度漂移: " << max_velocity_drift << "RPM" << std::endl;
        std::cout << "建议零点校正: " << -avg_current << "A" << std::endl;
    }
    
    void analyzeResponseTime(const std::vector<CalibrationData>& data) {
        std::cout << "\n--- 响应时间分析结果 ---" << std::endl;
        
        // 寻找上升时间（10%-90%）
        float target_10_percent = 0.05f;  // 10% of 0.5A
        float target_90_percent = 0.45f;  // 90% of 0.5A
        
        int rise_start_idx = -1;
        int rise_end_idx = -1;
        
        for (size_t i = 0; i < data.size(); i++) {
            if (data[i].target_current > 0.4f) { // 阶跃开始
                if (rise_start_idx == -1 && data[i].actual_current >= target_10_percent) {
                    rise_start_idx = i;
                }
                if (rise_start_idx != -1 && data[i].actual_current >= target_90_percent) {
                    rise_end_idx = i;
                    break;
                }
            }
        }
        
        if (rise_start_idx != -1 && rise_end_idx != -1) {
            float rise_time_ms = (rise_end_idx - rise_start_idx) * 10.0f; // 10ms采样间隔
            std::cout << "上升时间(10%-90%): " << rise_time_ms << "ms" << std::endl;
            std::cout << "建议控制频率: " << (rise_time_ms > 0 ? 1000.0f / (rise_time_ms * 5) : 10.0f) << "Hz" << std::endl;
        } else {
            std::cout << "无法测量上升时间" << std::endl;
            std::cout << "建议控制频率: 10.0Hz" << std::endl;
        }
    }
};

void printUsage(const char* program_name) {
    std::cout << "用法: " << program_name << " [电机ID] [标定类型]" << std::endl;
    std::cout << "电机ID: 1-8，默认为1" << std::endl;
    std::cout << "标定类型:" << std::endl;
    std::cout << "  all    - 完整标定（默认）" << std::endl;
    std::cout << "  dead   - 仅死区标定" << std::endl;
    std::cout << "  linear - 仅线性段标定" << std::endl;
    std::cout << "  drift  - 仅零漂标定" << std::endl;
    std::cout << "  response - 仅响应时间标定" << std::endl;
    std::cout << "示例:" << std::endl;
    std::cout << "  " << program_name << " 1 all      # 电机1完整标定" << std::endl;
    std::cout << "  " << program_name << " 1 dead     # 电机1死区标定" << std::endl;
}

int main(int argc, char* argv[]) {
    int motor_id = 1;
    std::string calibration_type = "all";
    
    // 解析命令行参数
    if (argc > 1) {
        if (std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help") {
            printUsage(argv[0]);
            return 0;
        }
        motor_id = std::atoi(argv[1]);
        if (motor_id < 1 || motor_id > 8) {
            std::cerr << "错误：无效的电机ID " << motor_id << std::endl;
            return -1;
        }
    }
    
    if (argc > 2) {
        calibration_type = argv[2];
    }
    
    std::cout << "电机标定程序" << std::endl;
    std::cout << "注意：请确保电机处于安全状态并已正确连接" << std::endl;
    std::cout << "电机ID: " << motor_id << std::endl;
    std::cout << "标定类型: " << calibration_type << std::endl;
    std::cout << std::endl;
    
    MotorCalibrator calibrator(motor_id);
    
    if (!calibrator.initialize()) {
        std::cerr << "标定程序初始化失败！" << std::endl;
        return -1;
    }
    
    try {
        if (calibration_type == "all" || calibration_type == "dead") {
            calibrator.calibrateDeadZone();
        }
        
        if (calibration_type == "all" || calibration_type == "linear") {
            calibrator.calibrateLinearRange();
        }
        
        if (calibration_type == "all" || calibration_type == "drift") {
            calibrator.calibrateZeroDrift();
        }
        
        if (calibration_type == "all" || calibration_type == "response") {
            calibrator.calibrateResponseTime();
        }
        
        // 保存标定数据
        std::string filename = "motor_" + std::to_string(motor_id) + "_calibration_" + calibration_type + ".csv";
        calibrator.saveCalibrationData(filename);
        
        std::cout << "\n=== 标定完成 ===" << std::endl;
        std::cout << "建议根据标定结果调整以下参数：" << std::endl;
        std::cout << "1. 死区补偿值" << std::endl;
        std::cout << "2. 零点校正值" << std::endl;
        std::cout << "3. PID控制参数" << std::endl;
        std::cout << "4. 控制频率设置" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "标定过程中发生异常: " << e.what() << std::endl;
        return -1;
    }
    
    return 0;
}
