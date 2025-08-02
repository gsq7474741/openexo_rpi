cmake_minimum_required(VERSION 3.16)
project(OpenExoRPi VERSION 1.0.0 LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置编译选项
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -DDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")

# 包含目录
include_directories(include)
include_directories(src)

# 查找必要的库
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

# 查找wiringPi库
find_library(WIRINGPI_LIBRARIES wiringPi)
if(NOT WIRINGPI_LIBRARIES)
    message(FATAL_ERROR "wiringPi library not found")
endif()

# 查找i2c库
find_library(I2C_LIBRARIES i2c)

# 查找蓝牙库
pkg_check_modules(BLUEZ REQUIRED bluez)

# 源文件
set(SOURCES
    src/main.cpp
    src/hal/gpio_hal.cpp
    src/hal/i2c_hal.cpp
    src/hal/spi_hal.cpp
    src/hal/can_hal.cpp
    src/sensors/bno055_linux.cpp
    src/sensors/fsr_sensor.cpp
    src/sensors/torque_sensor.cpp
    src/sensors/adc_mcp3008.cpp
    src/motor/can_motor.cpp
    src/control/controller.cpp
    src/control/joint.cpp
    src/control/side.cpp
    src/control/exo_controller.cpp
    src/communication/ble_manager.cpp
    src/communication/data_protocol.cpp
    src/utils/config_parser.cpp
    src/utils/logger.cpp
    src/utils/precise_timer.cpp
)

# 头文件
set(HEADERS
    include/hal/gpio_hal.h
    include/hal/i2c_hal.h
    include/hal/spi_hal.h
    include/hal/can_hal.h
    include/sensors/bno055_linux.h
    include/sensors/fsr_sensor.h
    include/sensors/torque_sensor.h
    include/sensors/adc_mcp3008.h
    include/motor/can_motor.h
    include/control/controller.h
    include/control/joint.h
    include/control/side.h
    include/control/exo_controller.h
    include/communication/ble_manager.h
    include/communication/data_protocol.h
    include/utils/config_parser.h
    include/utils/logger.h
    include/utils/precise_timer.h
    include/common/types.h
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# 链接库
target_link_libraries(${PROJECT_NAME}
    ${WIRINGPI_LIBRARIES}
    ${I2C_LIBRARIES}
    ${BLUEZ_LIBRARIES}
    Threads::Threads
    rt  # 实时库，用于高精度定时器
)

# 添加测试程序构建支持
option(BUILD_TESTS "Build test programs" ON)
if(BUILD_TESTS)
    add_subdirectory(tests)
endif()

# 安装规则
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

# 配置文件安装
install(DIRECTORY config/
    DESTINATION /etc/openexo
    FILES_MATCHING PATTERN "*.ini" PATTERN "*.conf"
)

# 脚本安装
install(DIRECTORY scripts/
    DESTINATION /usr/local/bin/openexo
    FILES_MATCHING PATTERN "*.sh"
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
)
