# OpenExo 测试程序构建配置
cmake_minimum_required(VERSION 3.16)

# 设置编译器标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 包含主项目的头文件目录
include_directories(../include)

# 设置源文件目录
set(MAIN_SRC_DIR ../src)

# 收集主项目的源文件（排除main.cpp）
file(GLOB_RECURSE MAIN_SOURCES 
    "${MAIN_SRC_DIR}/hal/*.cpp"
    "${MAIN_SRC_DIR}/sensors/*.cpp"
    "${MAIN_SRC_DIR}/motor/*.cpp"
    "${MAIN_SRC_DIR}/control/*.cpp"
    "${MAIN_SRC_DIR}/communication/*.cpp"
    "${MAIN_SRC_DIR}/utils/*.cpp"
)

# 创建静态库，包含主项目的所有功能模块
add_library(openexo_core STATIC ${MAIN_SOURCES})

# 链接系统库
target_link_libraries(openexo_core 
    pthread
    wiringPi
)

# 定义测试程序列表
set(TEST_PROGRAMS
    test_fsr
    test_motor
    test_new_motor
    test_imu
    test_torque_sensor
    test_led
    test_manager
    test_can
    test_can_hal
    verify_can_hal
    motor_calibration
    current_control_fix
    test_smooth_motor
    motor_id_programmer
    interactive_motor_control
    multi_motor_control
    simple_motor_control
    motor_control_demo
)

# 为每个测试程序创建可执行文件
foreach(TEST_PROGRAM ${TEST_PROGRAMS})
    add_executable(${TEST_PROGRAM} ${TEST_PROGRAM}.cpp)
    target_link_libraries(${TEST_PROGRAM} openexo_core pthread wiringPi)
    
    # 设置输出目录
    set_target_properties(${TEST_PROGRAM} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    )
endforeach()

# 创建测试运行脚本
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/run_tests.sh.in"
    "${CMAKE_CURRENT_BINARY_DIR}/run_tests.sh"
    @ONLY
)

# 设置脚本可执行权限
file(COPY "${CMAKE_CURRENT_BINARY_DIR}/run_tests.sh"
     DESTINATION "${CMAKE_CURRENT_BINARY_DIR}"
     FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE
                     GROUP_READ GROUP_EXECUTE
                     WORLD_READ WORLD_EXECUTE)
