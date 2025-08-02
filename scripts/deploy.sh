#!/bin/bash

# OpenExo 部署和运行管理脚本
# 用于系统部署、服务管理和运行监控

set -e

# 脚本目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

# 日志函数
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# 显示帮助信息
show_help() {
    echo "OpenExo 部署和运行管理脚本"
    echo ""
    echo "用法: $0 [命令] [选项]"
    echo ""
    echo "命令:"
    echo "  setup               初始化系统环境"
    echo "  build               编译项目"
    echo "  install             安装到系统"
    echo "  start               启动OpenExo服务"
    echo "  stop                停止OpenExo服务"
    echo "  restart             重启OpenExo服务"
    echo "  status              查看服务状态"
    echo "  logs                查看运行日志"
    echo "  test                运行系统测试"
    echo "  monitor             实时监控系统"
    echo "  backup              备份配置"
    echo "  restore             恢复配置"
    echo ""
    echo "选项:"
    echo "  -h, --help          显示此帮助信息"
    echo "  -v, --verbose       详细输出"
    echo "  -f, --force         强制执行"
    echo ""
    echo "示例:"
    echo "  $0 setup            # 初始化环境"
    echo "  $0 build            # 编译项目"
    echo "  $0 start            # 启动服务"
    echo "  $0 logs -f          # 实时查看日志"
}

# 检查权限
check_permissions() {
    if [ "$EUID" -ne 0 ]; then
        log_error "此操作需要root权限，请使用sudo运行"
        exit 1
    fi
}

# 初始化系统环境
setup_system() {
    log_info "初始化OpenExo系统环境..."
    
    # 运行环境配置脚本
    if [ -f "$SCRIPT_DIR/setup_environment.sh" ]; then
        bash "$SCRIPT_DIR/setup_environment.sh"
    else
        log_error "环境配置脚本不存在"
        exit 1
    fi
    
    log_success "系统环境初始化完成"
}

# 编译项目
build_project() {
    log_info "编译OpenExo项目..."
    
    if [ -f "$SCRIPT_DIR/build.sh" ]; then
        bash "$SCRIPT_DIR/build.sh" -r
    else
        log_error "构建脚本不存在"
        exit 1
    fi
    
    log_success "项目编译完成"
}

# 安装项目
install_project() {
    log_info "安装OpenExo到系统..."
    
    check_permissions
    
    if [ -f "$SCRIPT_DIR/build.sh" ]; then
        bash "$SCRIPT_DIR/build.sh" -r -i
    else
        log_error "构建脚本不存在"
        exit 1
    fi
    
    log_success "项目安装完成"
}

# 启动服务
start_service() {
    log_info "启动OpenExo服务..."
    
    check_permissions
    
    # 确保CAN接口已配置
    if [ -f "/usr/local/bin/setup_can.sh" ]; then
        /usr/local/bin/setup_can.sh
    fi
    
    # 启动服务
    systemctl start openexo.service
    systemctl enable openexo.service
    
    # 等待服务启动
    sleep 2
    
    if systemctl is-active --quiet openexo.service; then
        log_success "OpenExo服务启动成功"
    else
        log_error "OpenExo服务启动失败"
        systemctl status openexo.service
        exit 1
    fi
}

# 停止服务
stop_service() {
    log_info "停止OpenExo服务..."
    
    check_permissions
    
    systemctl stop openexo.service
    
    if ! systemctl is-active --quiet openexo.service; then
        log_success "OpenExo服务已停止"
    else
        log_error "OpenExo服务停止失败"
        exit 1
    fi
}

# 重启服务
restart_service() {
    log_info "重启OpenExo服务..."
    
    check_permissions
    
    systemctl restart openexo.service
    
    # 等待服务启动
    sleep 2
    
    if systemctl is-active --quiet openexo.service; then
        log_success "OpenExo服务重启成功"
    else
        log_error "OpenExo服务重启失败"
        systemctl status openexo.service
        exit 1
    fi
}

# 查看服务状态
show_status() {
    log_info "OpenExo系统状态:"
    echo ""
    
    # 服务状态
    echo "=== 服务状态 ==="
    if systemctl is-active --quiet openexo.service; then
        echo -e "OpenExo服务: ${GREEN}运行中${NC}"
    else
        echo -e "OpenExo服务: ${RED}已停止${NC}"
    fi
    
    if systemctl is-active --quiet openexo-can.service; then
        echo -e "CAN服务: ${GREEN}运行中${NC}"
    else
        echo -e "CAN服务: ${RED}已停止${NC}"
    fi
    
    echo ""
    
    # 硬件状态
    echo "=== 硬件状态 ==="
    
    # I2C设备
    echo "I2C设备:"
    if command -v i2cdetect &> /dev/null; then
        i2cdetect -y 1 2>/dev/null | grep -E "[0-9a-f]{2}" | wc -l | xargs echo "  检测到设备数量:"
    else
        echo "  I2C工具不可用"
    fi
    
    # CAN接口
    echo "CAN接口:"
    if ip link show can0 &> /dev/null; then
        echo -e "  can0: ${GREEN}已配置${NC}"
        ip -details link show can0 | grep -o "bitrate [0-9]*" || true
    else
        echo -e "  can0: ${RED}未配置${NC}"
    fi
    
    # GPIO状态
    echo "GPIO状态:"
    if command -v gpio &> /dev/null; then
        echo "  wiringPi: 可用"
    else
        echo "  wiringPi: 不可用"
    fi
    
    echo ""
    
    # 系统资源
    echo "=== 系统资源 ==="
    echo "CPU使用率: $(top -bn1 | grep "Cpu(s)" | awk '{print $2}' | cut -d'%' -f1)%"
    echo "内存使用: $(free | grep Mem | awk '{printf "%.1f%%", $3/$2 * 100.0}')"
    echo "磁盘使用: $(df -h / | awk 'NR==2{printf "%s", $5}')"
    echo "温度: $(vcgencmd measure_temp 2>/dev/null | cut -d'=' -f2 || echo "不可用")"
}

# 查看日志
show_logs() {
    local follow_flag=""
    
    if [ "$1" = "-f" ] || [ "$1" = "--follow" ]; then
        follow_flag="-f"
        log_info "实时查看OpenExo日志 (按Ctrl+C退出)..."
    else
        log_info "查看OpenExo日志 (最近100行)..."
    fi
    
    journalctl -u openexo.service $follow_flag -n 100
}

# 运行测试
run_tests() {
    log_info "运行OpenExo系统测试..."
    
    check_permissions
    
    # 停止服务（如果正在运行）
    if systemctl is-active --quiet openexo.service; then
        log_info "停止服务以运行测试..."
        systemctl stop openexo.service
    fi
    
    # 运行测试
    if [ -f "$PROJECT_ROOT/build/OpenExoRPi" ]; then
        "$PROJECT_ROOT/build/OpenExoRPi" --test
    else
        log_error "可执行文件不存在，请先编译项目"
        exit 1
    fi
    
    log_success "测试完成"
}

# 实时监控
monitor_system() {
    log_info "启动OpenExo系统监控 (按Ctrl+C退出)..."
    
    while true; do
        clear
        echo "OpenExo 系统监控 - $(date)"
        echo "========================================"
        
        # 服务状态
        if systemctl is-active --quiet openexo.service; then
            echo -e "服务状态: ${GREEN}运行中${NC}"
        else
            echo -e "服务状态: ${RED}已停止${NC}"
        fi
        
        # 系统资源
        echo "CPU: $(top -bn1 | grep "Cpu(s)" | awk '{print $2}' | cut -d'%' -f1)%"
        echo "内存: $(free | grep Mem | awk '{printf "%.1f%%", $3/$2 * 100.0}')"
        echo "温度: $(vcgencmd measure_temp 2>/dev/null | cut -d'=' -f2 || echo "N/A")"
        
        # 最新日志
        echo ""
        echo "最新日志:"
        echo "--------"
        journalctl -u openexo.service --no-pager -n 5 | tail -n 5
        
        sleep 5
    done
}

# 备份配置
backup_config() {
    local backup_dir="/home/$(logname)/openexo_backup_$(date +%Y%m%d_%H%M%S)"
    
    log_info "备份OpenExo配置到: $backup_dir"
    
    mkdir -p "$backup_dir"
    
    # 备份配置文件
    if [ -d "/etc/openexo" ]; then
        cp -r /etc/openexo "$backup_dir/"
    fi
    
    # 备份systemd服务文件
    if [ -f "/etc/systemd/system/openexo.service" ]; then
        cp /etc/systemd/system/openexo.service "$backup_dir/"
    fi
    
    if [ -f "/etc/systemd/system/openexo-can.service" ]; then
        cp /etc/systemd/system/openexo-can.service "$backup_dir/"
    fi
    
    # 备份boot配置
    cp /boot/config.txt "$backup_dir/"
    
    # 备份udev规则
    if [ -d "/etc/udev/rules.d" ]; then
        cp /etc/udev/rules.d/99-*.rules "$backup_dir/" 2>/dev/null || true
    fi
    
    # 创建备份信息文件
    cat > "$backup_dir/backup_info.txt" << EOF
OpenExo配置备份
备份时间: $(date)
系统版本: $(cat /etc/os-release | grep PRETTY_NAME | cut -d'"' -f2)
内核版本: $(uname -r)
备份内容:
- 配置文件 (/etc/openexo)
- systemd服务文件
- boot配置 (config.txt)
- udev规则
EOF
    
    # 设置权限
    chown -R $(logname):$(logname) "$backup_dir"
    
    log_success "配置备份完成: $backup_dir"
}

# 恢复配置
restore_config() {
    local backup_dir="$1"
    
    if [ -z "$backup_dir" ]; then
        log_error "请指定备份目录"
        echo "用法: $0 restore <备份目录>"
        exit 1
    fi
    
    if [ ! -d "$backup_dir" ]; then
        log_error "备份目录不存在: $backup_dir"
        exit 1
    fi
    
    log_info "从备份恢复OpenExo配置: $backup_dir"
    
    check_permissions
    
    # 恢复配置文件
    if [ -d "$backup_dir/openexo" ]; then
        cp -r "$backup_dir/openexo" /etc/
    fi
    
    # 恢复systemd服务文件
    if [ -f "$backup_dir/openexo.service" ]; then
        cp "$backup_dir/openexo.service" /etc/systemd/system/
    fi
    
    if [ -f "$backup_dir/openexo-can.service" ]; then
        cp "$backup_dir/openexo-can.service" /etc/systemd/system/
    fi
    
    # 恢复udev规则
    if ls "$backup_dir"/99-*.rules 1> /dev/null 2>&1; then
        cp "$backup_dir"/99-*.rules /etc/udev/rules.d/
    fi
    
    # 重新加载systemd
    systemctl daemon-reload
    
    log_warning "boot配置 (config.txt) 需要手动恢复"
    log_success "配置恢复完成"
}

# 主函数
main() {
    local command="$1"
    shift || true
    
    case "$command" in
        setup)
            setup_system
            ;;
        build)
            build_project
            ;;
        install)
            install_project
            ;;
        start)
            start_service
            ;;
        stop)
            stop_service
            ;;
        restart)
            restart_service
            ;;
        status)
            show_status
            ;;
        logs)
            show_logs "$@"
            ;;
        test)
            run_tests
            ;;
        monitor)
            monitor_system
            ;;
        backup)
            backup_config
            ;;
        restore)
            restore_config "$@"
            ;;
        -h|--help|help|"")
            show_help
            ;;
        *)
            log_error "未知命令: $command"
            show_help
            exit 1
            ;;
    esac
}

# 运行主函数
main "$@"
