#include <iostream>
#include <thread>
#include <chrono>
#include <signal.h>
#include <atomic>

// Arduino兼容层
#include "arduino_compat.h"

// HAL层
#include "hal/gpio_hal.h"
#include "hal/i2c_hal.h"
#include "hal/spi_hal.h"
#include "hal/can_hal.h"

// 传感器
#include "sensors/bno055_linux.h"
#include "sensors/adc_mcp3008.h"

// 通用类型
#include "common/types.h"

using namespace openexo;

// 全局控制变量
std::atomic<bool> running(true);

// 信号处理函数
void signalHandler(int signal) {
    std::cout << "\n接收到信号 " << signal << "，正在安全退出..." << std::endl;
    running = false;
}

// 系统初始化
bool initializeSystem() {
    std::cout << "正在初始化OpenExo系统..." << std::endl;
    
    // 初始化HAL层
    std::cout << "初始化GPIO..." << std::endl;
    if (!hal::GPIO_HAL::init()) {
        std::cerr << "GPIO初始化失败!" << std::endl;
        return false;
    }
    
    std::cout << "初始化I2C..." << std::endl;
    if (!hal::I2C_HAL::init()) {
        std::cerr << "I2C初始化失败!" << std::endl;
        return false;
    }
    
    std::cout << "初始化SPI..." << std::endl;
    if (!hal::SPI_HAL::init(0)) {
        std::cerr << "SPI初始化失败!" << std::endl;
        return false;
    }
    
    std::cout << "初始化CAN..." << std::endl;
    if (!hal::CAN_HAL::init("can0", 250000)) {
        std::cout << "警告: CAN初始化失败，将在无CAN模式下运行" << std::endl;
    }
    
    // 初始化传感器
    std::cout << "初始化MCP3008 ADC..." << std::endl;
    if (!sensors::MCP3008_ADC::init()) {
        std::cout << "警告: MCP3008初始化失败，模拟输入将不可用" << std::endl;
    }
    
    std::cout << "初始化BNO055 IMU..." << std::endl;
    sensors::BNO055_Linux imu(-1, 0x28);
    if (!imu.begin()) {
        std::cout << "警告: BNO055初始化失败，IMU数据将不可用" << std::endl;
    }
    
    std::cout << "系统初始化完成!" << std::endl;
    return true;
}

// 传感器数据读取线程
void sensorThread() {
    sensors::BNO055_Linux imu(-1, 0x28);
    imu.begin();
    
    IMUData imu_data;
    FSRData fsr_data;
    
    std::cout << "传感器线程启动" << std::endl;
    
    while (running) {
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // 读取IMU数据
        if (imu.getIMUData(imu_data)) {
            // 这里可以处理IMU数据
            // 例如：发送到控制算法或记录日志
        }
        
        // 读取FSR数据（通过MCP3008）
        if (sensors::MCP3008_ADC::isInitialized()) {
            fsr_data.left_heel = sensors::MCP3008_ADC::readVoltage(0);
            fsr_data.left_toe = sensors::MCP3008_ADC::readVoltage(1);
            fsr_data.right_heel = sensors::MCP3008_ADC::readVoltage(2);
            fsr_data.right_toe = sensors::MCP3008_ADC::readVoltage(3);
            fsr_data.timestamp = hal::GPIO_HAL::micros();
        }
        
        // 控制循环频率为100Hz
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        auto sleep_time = std::chrono::milliseconds(10) - duration;
        
        if (sleep_time > std::chrono::milliseconds(0)) {
            std::this_thread::sleep_for(sleep_time);
        }
    }
    
    std::cout << "传感器线程退出" << std::endl;
}

// 控制算法线程
void controlThread() {
    std::cout << "控制线程启动" << std::endl;
    
    // 这里将集成原Arduino的控制算法
    // 例如：Controller、Joint、Side等类的功能
    
    while (running) {
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // 执行控制算法
        // 1. 读取传感器数据
        // 2. 运行控制算法
        // 3. 发送电机命令
        
        // 控制循环频率为1000Hz
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
        auto sleep_time = std::chrono::microseconds(1000) - duration;
        
        if (sleep_time > std::chrono::microseconds(0)) {
            std::this_thread::sleep_for(sleep_time);
        }
    }
    
    std::cout << "控制线程退出" << std::endl;
}

// 通信线程
void communicationThread() {
    std::cout << "通信线程启动" << std::endl;
    
    // 这里将集成原Arduino Nano的蓝牙通信功能
    // 例如：ExoBLE、BleManager等类的功能
    
    while (running) {
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // 处理蓝牙通信
        // 1. 接收上位机命令
        // 2. 发送状态数据
        // 3. 处理配置更新
        
        // 通信循环频率为50Hz
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        auto sleep_time = std::chrono::milliseconds(20) - duration;
        
        if (sleep_time > std::chrono::milliseconds(0)) {
            std::this_thread::sleep_for(sleep_time);
        }
    }
    
    std::cout << "通信线程退出" << std::endl;
}

// 状态监控线程
void statusThread() {
    std::cout << "状态监控线程启动" << std::endl;
    
    SystemStatus status;
    uint32_t loop_count = 0;
    
    while (running) {
        loop_count++;
        
        // 每5秒输出一次状态信息
        if (loop_count % 50 == 0) {
            std::cout << "系统运行状态:" << std::endl;
            std::cout << "  运行时间: " << loop_count / 10 << " 秒" << std::endl;
            
            // 检查各个模块状态
            std::cout << "  GPIO: " << (hal::GPIO_HAL::isInitialized() ? "正常" : "错误") << std::endl;
            std::cout << "  I2C: " << (hal::I2C_HAL::isInitialized() ? "正常" : "错误") << std::endl;
            std::cout << "  SPI: " << (hal::SPI_HAL::isInitialized() ? "正常" : "错误") << std::endl;
            std::cout << "  CAN: " << (hal::CAN_HAL::isInitialized() ? "正常" : "错误") << std::endl;
            std::cout << "  ADC: " << (sensors::MCP3008_ADC::isInitialized() ? "正常" : "错误") << std::endl;
            
            // 检查IMU连接状态
            sensors::BNO055_Linux imu(-1, 0x28);
            std::cout << "  IMU: " << (imu.isConnected() ? "正常" : "错误") << std::endl;
            
            std::cout << std::endl;
        }
        
        // 状态监控频率为10Hz
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    std::cout << "状态监控线程退出" << std::endl;
}

// 测试函数
void runTests() {
    std::cout << "\n=== 运行系统测试 ===" << std::endl;
    
    // 测试GPIO
    std::cout << "测试GPIO..." << std::endl;
    pinMode(18, OUTPUT);  // 使用Arduino兼容接口
    for (int i = 0; i < 5; i++) {
        digitalWrite(18, HIGH);
        delay(100);
        digitalWrite(18, LOW);
        delay(100);
    }
    std::cout << "GPIO测试完成" << std::endl;
    
    // 测试I2C设备扫描
    std::cout << "扫描I2C设备..." << std::endl;
    auto devices = hal::I2C_HAL::scanDevices();
    std::cout << "发现 " << devices.size() << " 个I2C设备:" << std::endl;
    for (uint8_t addr : devices) {
        std::cout << "  地址: 0x" << std::hex << static_cast<int>(addr) << std::dec << std::endl;
    }
    
    // 测试IMU
    std::cout << "测试IMU..." << std::endl;
    sensors::BNO055_Linux imu(-1, 0x28);
    if (imu.begin()) {
        float roll, pitch, yaw;
        if (imu.getEuler(roll, pitch, yaw)) {
            std::cout << "欧拉角: Roll=" << roll << "°, Pitch=" << pitch << "°, Yaw=" << yaw << "°" << std::endl;
        }
        
        uint8_t sys, gyro, accel, mag;
        imu.getCalibration(sys, gyro, accel, mag);
        std::cout << "校准状态: Sys=" << static_cast<int>(sys) 
                  << ", Gyro=" << static_cast<int>(gyro)
                  << ", Accel=" << static_cast<int>(accel)
                  << ", Mag=" << static_cast<int>(mag) << std::endl;
    }
    
    // 测试ADC
    if (sensors::MCP3008_ADC::isInitialized()) {
        std::cout << "测试ADC..." << std::endl;
        for (int ch = 0; ch < 8; ch++) {
            uint16_t raw = sensors::MCP3008_ADC::readChannel(ch);
            float voltage = sensors::MCP3008_ADC::readVoltage(ch);
            std::cout << "通道" << ch << ": " << raw << " (原始值), " << voltage << "V" << std::endl;
        }
    }
    
    std::cout << "=== 测试完成 ===" << std::endl;
}

int main(int argc, char* argv[]) {
    std::cout << "OpenExo 树莓派版本启动中..." << std::endl;
    std::cout << "版本: 1.0.0" << std::endl;
    std::cout << "构建时间: " << __DATE__ << " " << __TIME__ << std::endl;
    std::cout << std::endl;
    
    // 设置信号处理
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // 检查命令行参数
    bool test_mode = false;
    if (argc > 1 && std::string(argv[1]) == "--test") {
        test_mode = true;
    }
    
    // 初始化系统
    if (!initializeSystem()) {
        std::cerr << "系统初始化失败!" << std::endl;
        return 1;
    }
    
    if (test_mode) {
        // 运行测试模式
        runTests();
        std::cout << "测试模式完成，按Ctrl+C退出..." << std::endl;
        while (running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    } else {
        // 启动各个线程
        std::cout << "启动多线程系统..." << std::endl;
        
        std::thread sensor_thread(sensorThread);
        std::thread control_thread(controlThread);
        std::thread comm_thread(communicationThread);
        std::thread status_thread(statusThread);
        
        std::cout << "所有线程已启动，系统正在运行..." << std::endl;
        std::cout << "按Ctrl+C安全退出" << std::endl;
        
        // 等待退出信号
        while (running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        std::cout << "正在停止所有线程..." << std::endl;
        
        // 等待所有线程结束
        sensor_thread.join();
        control_thread.join();
        comm_thread.join();
        status_thread.join();
    }
    
    // 清理资源
    std::cout << "清理系统资源..." << std::endl;
    hal::CAN_HAL::close();
    hal::SPI_HAL::close();
    hal::I2C_HAL::close();
    sensors::MCP3008_ADC::close();
    
    std::cout << "OpenExo系统已安全退出" << std::endl;
    return 0;
}
