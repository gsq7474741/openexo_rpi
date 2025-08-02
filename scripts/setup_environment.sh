#!/bin/bash

# OpenExo 树莓派5环境配置脚本
# 用于自动化安装和配置所有必要的依赖和硬件接口

set -e  # 遇到错误立即退出

echo "=========================================="
echo "OpenExo 树莓派5环境配置脚本"
echo "=========================================="
echo ""

# 检查是否以root权限运行
if [ "$EUID" -ne 0 ]; then
    echo "请使用sudo权限运行此脚本:"
    echo "sudo bash $0"
    exit 1
fi

# 获取实际用户名（即使使用sudo）
REAL_USER=${SUDO_USER:-$USER}
REAL_HOME=$(eval echo ~$REAL_USER)

echo "当前用户: $REAL_USER"
echo "用户目录: $REAL_HOME"
echo ""

# 1. 更新系统
echo "1. 更新系统包..."
apt update
apt upgrade -y

# 2. 安装基础开发工具
echo "2. 安装基础开发工具..."
apt install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libtool \
    autoconf \
    wget \
    curl \
    vim \
    htop

# 3. 安装GPIO控制库
echo "3. 安装GPIO控制库..."

# 安装wiringPi
echo "   安装wiringPi..."
apt install -y wiringpi libwiringpi-dev

# 验证wiringPi安装
if command -v gpio &> /dev/null; then
    echo "   wiringPi安装成功: $(gpio -v)"
else
    echo "   警告: wiringPi安装可能失败"
fi

# 安装pigpio作为备选
# echo "   安装pigpio..."
# apt install -y pigpio python3-pigpio
# systemctl enable pigpiod
# systemctl start pigpiod

# 4. 安装I2C工具
echo "4. 安装I2C工具..."
apt install -y i2c-tools libi2c-dev

# # 5. 安装SPI工具
# echo "5. 安装SPI工具..."
# apt install -y libspidev-dev

# 6. 安装CAN工具
echo "6. 安装CAN工具..."
apt install -y can-utils

# 7. 安装蓝牙工具
echo "7. 安装蓝牙工具..."
apt install -y bluez bluez-tools libbluetooth-dev

# 8. 配置硬件接口
echo "8. 配置硬件接口..."

# 备份原始配置
cp /boot/firmware/config.txt /boot/firmware/config.txt.backup.$(date +%Y%m%d_%H%M%S)

# 启用I2C
if ! grep -q "dtparam=i2c_arm=on" /boot/firmware/config.txt; then
    echo "dtparam=i2c_arm=on" >> /boot/firmware/config.txt
    echo "   已启用I2C"
fi

# # 启用SPI
# if ! grep -q "dtparam=spi=on" /boot/config.txt; then
#     echo "dtparam=spi=on" >> /boot/config.txt
#     echo "   已启用SPI"
# fi

# 启用串口
if ! grep -q "enable_uart=1" /boot/firmware/config.txt; then
    echo "enable_uart=1" >> /boot/firmware/config.txt
    echo "   已启用UART"
fi

# # 配置CAN接口（MCP2515）
# if ! grep -q "dtoverlay=mcp2515" /boot/firmware/config.txt; then
#     cat >> /boot/firmware/config.txt << EOF

# # CAN配置 (MCP2515)
# dtoverlay=mcp2515-can0,oscillator=16000000,interrupt=25
# dtoverlay=spi1-1cs
# EOF
#     echo "   已配置CAN接口"
# fi

# 9. 配置用户权限
echo "9. 配置用户权限..."

# 将用户添加到相关组
usermod -a -G gpio,i2c,spi,dialout $REAL_USER

# 配置I2C权限
if [ ! -f /etc/udev/rules.d/99-i2c.rules ]; then
    cat > /etc/udev/rules.d/99-i2c.rules << EOF
SUBSYSTEM=="i2c-dev", GROUP="i2c", MODE="0664"
EOF
    echo "   已配置I2C权限"
fi

# 配置SPI权限
if [ ! -f /etc/udev/rules.d/99-spi.rules ]; then
    cat > /etc/udev/rules.d/99-spi.rules << EOF
SUBSYSTEM=="spidev", GROUP="spi", MODE="0664"
EOF
    echo "   已配置SPI权限"
fi

# 配置GPIO权限
if [ ! -f /etc/udev/rules.d/99-gpio.rules ]; then
    cat > /etc/udev/rules.d/99-gpio.rules << EOF
SUBSYSTEM=="gpio", GROUP="gpio", MODE="0664"
SUBSYSTEM=="gpio", KERNEL=="gpiochip*", ACTION=="add", RUN+="/bin/chgrp gpio /sys/class/gpio/export /sys/class/gpio/unexport"
SUBSYSTEM=="gpio", KERNEL=="gpio*", ACTION=="add", RUN+="/bin/chgrp gpio /sys%p/active_low /sys%p/direction /sys%p/edge /sys%p/value"
EOF
    echo "   已配置GPIO权限"
fi

# 10. 创建CAN网络配置
echo "10. 配置CAN网络..."

# 创建CAN接口启动脚本
cat > /usr/local/bin/setup_can.sh << 'EOF'
#!/bin/bash
# CAN接口配置脚本

# 检查MCP2515是否存在
if [ -d "/sys/class/net/can0" ]; then
    echo "配置CAN0接口..."
    
    # 关闭接口
    ip link set can0 down 2>/dev/null || true
    
    # 设置波特率
    ip link set can0 type can bitrate 250000
    
    # 启动接口
    ip link set can0 up
    
    echo "CAN0接口已启动 (250kbps)"
else
    echo "警告: 未找到CAN0接口，请检查MCP2515连接"
fi
EOF

chmod +x /usr/local/bin/setup_can.sh

# 创建systemd服务
cat > /etc/systemd/system/openexo-can.service << EOF
[Unit]
Description=OpenExo CAN Interface Setup
After=network.target

[Service]
Type=oneshot
ExecStart=/usr/local/bin/setup_can.sh
RemainAfterExit=yes

[Install]
WantedBy=multi-user.target
EOF

systemctl enable openexo-can.service

# 11. 创建开发环境配置
echo "11. 创建开发环境配置..."

# 为用户创建.bashrc配置
cat >> $REAL_HOME/.bashrc << 'EOF'

# OpenExo开发环境配置
export OPENEXO_ROOT="$HOME/OpenExo"
export PATH="$PATH:$OPENEXO_ROOT/openexo_rpi/build"

# 便捷别名
alias openexo-build="cd $OPENEXO_ROOT/openexo_rpi && mkdir -p build && cd build && cmake .. && make"
alias openexo-test="cd $OPENEXO_ROOT/openexo_rpi/build && sudo ./OpenExoRPi --test"
alias openexo-run="cd $OPENEXO_ROOT/openexo_rpi/build && sudo ./OpenExoRPi"
alias openexo-can="sudo /usr/local/bin/setup_can.sh"

# 开发工具函数
openexo-status() {
    echo "=== OpenExo系统状态 ==="
    echo "I2C设备:"
    i2cdetect -y 1 2>/dev/null || echo "  I2C未启用或无设备"
    echo ""
    echo "CAN接口:"
    ip link show can0 2>/dev/null || echo "  CAN接口未配置"
    echo ""
    echo "GPIO状态:"
    gpio readall 2>/dev/null || echo "  GPIO工具不可用"
}
EOF

chown $REAL_USER:$REAL_USER $REAL_HOME/.bashrc

# 12. 验证安装
echo "12. 验证安装..."

echo "   检查必要工具..."
TOOLS=("cmake" "make" "gcc" "g++" "i2cdetect" "gpio")
for tool in "${TOOLS[@]}"; do
    if command -v $tool &> /dev/null; then
        echo "   ✓ $tool"
    else
        echo "   ✗ $tool (未找到)"
    fi
done

echo ""
echo "=========================================="
echo "环境配置完成!"
echo "=========================================="
echo ""
echo "重要提示:"
echo "1. 请重启系统以使硬件接口配置生效:"
echo "   sudo reboot"
echo ""
echo "2. 重启后可以使用以下命令验证:"
echo "   openexo-status      # 查看系统状态"
echo "   openexo-build       # 编译项目"
echo "   openexo-test        # 运行测试"
echo "   openexo-run         # 运行主程序"
echo ""
echo "3. CAN接口需要连接MCP2515模块:"
echo "   - VCC -> 3.3V"
echo "   - GND -> GND"
echo "   - CS  -> GPIO8 (SPI CE0)"
echo "   - SO  -> GPIO9 (SPI MISO)"
echo "   - SI  -> GPIO10 (SPI MOSI)"
echo "   - SCK -> GPIO11 (SPI CLK)"
echo "   - INT -> GPIO25"
echo ""
echo "4. I2C设备连接:"
echo "   - SDA -> GPIO2"
echo "   - SCL -> GPIO3"
echo ""
echo "配置日志已保存到: /var/log/openexo-setup.log"

# 保存日志
exec > >(tee -a /var/log/openexo-setup.log)
exec 2>&1

echo "环境配置脚本执行完成: $(date)"
