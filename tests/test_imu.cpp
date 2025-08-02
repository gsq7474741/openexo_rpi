/*
 * IMU传感器测试程序 - 树莓派版本
 * 移植自原Arduino版本的ThighIMU测试
 * 测试BNO055 IMU传感器的基本功能
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <iomanip>
#include "../include/sensors/bno055_linux.h"
#include "../include/hal/i2c_hal.h"
#include "../include/common/types.h"

using namespace openexo::sensors;
using namespace openexo::hal;

class IMUTest {
private:
    BNO055_Linux* left_imu;
    BNO055_Linux* right_imu;
    bool test_both_sides;
    
public:
    IMUTest(bool both_sides = false) : test_both_sides(both_sides) {
        // 初始化I2C
        I2C_HAL::init();
        
        // 创建IMU实例
        left_imu = new BNO055_Linux(1, 0x28);  // I2C总线1，地址0x28
        
        if (test_both_sides) {
            right_imu = new BNO055_Linux(1, 0x29);  // I2C总线1，地址0x29
        } else {
            right_imu = nullptr;
        }
        
        std::cout << "IMU测试程序启动" << std::endl;
        if (test_both_sides) {
            std::cout << "测试双侧IMU" << std::endl;
            std::cout << "Left_Roll,Left_Pitch,Left_Yaw,Right_Roll,Right_Pitch,Right_Yaw" << std::endl;
        } else {
            std::cout << "测试左侧IMU" << std::endl;
            std::cout << "Roll,Pitch,Yaw,AccX,AccY,AccZ" << std::endl;
        }
        
        // 初始化IMU
        initializeIMUs();
    }
    
    ~IMUTest() {
        delete left_imu;
        if (right_imu) {
            delete right_imu;
        }
        // I2C_HAL::cleanup(); // 不需要显式清理
    }
    
    void initializeIMUs() {
        std::cout << "正在初始化IMU传感器..." << std::endl;
        
        if (!left_imu->begin()) {
            std::cerr << "左侧IMU初始化失败" << std::endl;
            throw std::runtime_error("左侧IMU初始化失败");
        }
        std::cout << "左侧IMU初始化成功" << std::endl;
        
        if (test_both_sides && right_imu) {
            if (!right_imu->begin()) {
                std::cerr << "右侧IMU初始化失败" << std::endl;
                throw std::runtime_error("右侧IMU初始化失败");
            }
            std::cout << "右侧IMU初始化成功" << std::endl;
        }
        
        // 等待传感器稳定
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        std::cout << "IMU传感器初始化完成" << std::endl;
    }
    
    void run() {
        auto last_time = std::chrono::steady_clock::now();
        const int read_period_ms = 10;  // 100Hz读取频率
        
        while (true) {
            auto current_time = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - last_time).count();
            
            if (elapsed >= read_period_ms) {
                try {
                    // 读取左侧IMU数据
                    float roll, pitch, yaw, ax, ay, az;
                    if (left_imu->getEuler(roll, pitch, yaw) && left_imu->getAccel(ax, ay, az)) {
                        if (test_both_sides && right_imu) {
                            // 读取右侧IMU数据
                            float r_roll, r_pitch, r_yaw;
                            if (right_imu->getEuler(r_roll, r_pitch, r_yaw)) {
                                // 输出双侧数据
                                std::cout << std::fixed << std::setprecision(2)
                                         << roll << ","
                                         << pitch << ","
                                         << yaw << ","
                                         << r_roll << ","
                                         << r_pitch << ","
                                         << r_yaw << std::endl;
                            } else {
                                std::cerr << "右侧IMU读取失败" << std::endl;
                            }
                        } else {
                            // 输出单侧详细数据
                            std::cout << std::fixed << std::setprecision(2)
                                     << roll << ","
                                     << pitch << ","
                                     << yaw << ","
                                     << ax << ","
                                     << ay << ","
                                     << az << std::endl;
                        }
                    } else {
                        std::cerr << "左侧IMU读取失败" << std::endl;
                    }
                } catch (const std::exception& e) {
                    std::cerr << "IMU读取错误: " << e.what() << std::endl;
                }
                
                last_time = current_time;
            }
            
            // 短暂休眠避免CPU占用过高
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    }
};

int main(int argc, char* argv[]) {
    bool test_both = false;
    
    // 解析命令行参数
    if (argc > 1) {
        std::string mode(argv[1]);
        if (mode == "both" || mode == "dual") {
            test_both = true;
        }
    }
    
    std::cout << "BNO055 IMU传感器测试程序" << std::endl;
    std::cout << "注意：请确保I2C总线已正确配置并连接IMU传感器" << std::endl;
    std::cout << "使用参数 'both' 可测试双侧IMU" << std::endl;
    std::cout << "按Ctrl+C退出程序" << std::endl;
    
    try {
        IMUTest test(test_both);
        test.run();
    } catch (const std::exception& e) {
        std::cerr << "IMU测试错误: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
