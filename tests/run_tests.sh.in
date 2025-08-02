#!/bin/bash

# OpenExo 测试程序运行脚本
# 自动生成的脚本，用于运行各种硬件测试

echo "=== OpenExo 硬件测试脚本 ==="
echo "可用的测试程序："
echo "  ./test_fsr [left|right]     - FSR足底压力传感器测试"
echo "  ./test_motor                - CAN电机控制测试"
echo "  ./test_new_motor            - 新型CAN电机控制测试"
echo "  ./test_imu [both]           - BNO055 IMU惯性传感器测试"
echo "  ./test_torque_sensor        - 扭矩传感器测试"
echo "  ./test_led [r_pin g_pin b_pin] - RGB状态LED测试"
echo "  ./test_manager              - 交互式测试管理器"
echo ""
echo "使用示例："
echo "  ./run_tests.sh fsr          - 运行FSR测试"
echo "  ./run_tests.sh motor        - 运行电机测试"
echo "  ./run_tests.sh manager      - 启动测试管理器"
echo ""

if [ $# -eq 0 ]; then
    echo "请指定要运行的测试程序，或使用 'manager' 启动交互式管理器"
    exit 1
fi

TEST_NAME=$1
shift  # 移除第一个参数，剩余参数传递给测试程序

case $TEST_NAME in
    "fsr")
        echo "启动FSR传感器测试..."
        ./test_fsr $@
        ;;
    "motor")
        echo "启动电机测试..."
        echo "警告：请确保CAN总线已正确配置！"
        ./test_motor $@
        ;;
    "new_motor")
        echo "启动新型电机测试..."
        echo "警告：请确保CAN总线已正确配置！"
        echo "测试模式：电流环、速度环、位置环"
        ./test_new_motor $@
        ;;
    "imu")
        echo "启动IMU传感器测试..."
        ./test_imu $@
        ;;
    "torque")
        echo "启动扭矩传感器测试..."
        ./test_torque_sensor $@
        ;;
    "led")
        echo "启动LED测试..."
        ./test_led $@
        ;;
    "manager")
        echo "启动测试管理器..."
        ./test_manager
        ;;
    *)
        echo "未知的测试程序: $TEST_NAME"
        echo "可用选项: fsr, motor, imu, torque, led, manager"
        exit 1
        ;;
esac
