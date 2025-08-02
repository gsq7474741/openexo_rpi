#!/bin/bash

# OpenExo 项目构建脚本
# 自动化编译、测试和部署流程

set -e  # 遇到错误立即退出

# 脚本目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_ROOT/build"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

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
    echo "OpenExo 项目构建脚本"
    echo ""
    echo "用法: $0 [选项]"
    echo ""
    echo "选项:"
    echo "  -h, --help          显示此帮助信息"
    echo "  -c, --clean         清理构建目录"
    echo "  -d, --debug         调试模式构建"
    echo "  -r, --release       发布模式构建 (默认)"
    echo "  -t, --test          构建后运行测试"
    echo "  -i, --install       安装到系统"
    echo "  -v, --verbose       详细输出"
    echo "  --cmake-args ARGS   传递额外参数给cmake"
    echo "  --make-args ARGS    传递额外参数给make"
    echo ""
    echo "示例:"
    echo "  $0                  # 标准构建"
    echo "  $0 -c -d -t         # 清理+调试构建+测试"
    echo "  $0 -r -i            # 发布构建+安装"
    echo "  $0 --cmake-args=\"-DCUSTOM_FLAG=ON\""
}

# 检查依赖
check_dependencies() {
    log_info "检查构建依赖..."
    
    local missing_deps=()
    
    # 检查必要工具
    for tool in cmake make gcc g++; do
        if ! command -v $tool &> /dev/null; then
            missing_deps+=($tool)
        fi
    done
    
    # 检查库
    if ! pkg-config --exists bluez; then
        missing_deps+=("libbluetooth-dev")
    fi
    
    if [ ${#missing_deps[@]} -ne 0 ]; then
        log_error "缺少以下依赖: ${missing_deps[*]}"
        log_info "请运行环境配置脚本: sudo bash scripts/setup_environment.sh"
        exit 1
    fi
    
    log_success "所有依赖检查通过"
}

# 清理构建目录
clean_build() {
    log_info "清理构建目录..."
    if [ -d "$BUILD_DIR" ]; then
        rm -rf "$BUILD_DIR"
        log_success "构建目录已清理"
    else
        log_info "构建目录不存在，无需清理"
    fi
}

# 创建构建目录
create_build_dir() {
    log_info "创建构建目录..."
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"
}

# 配置项目
configure_project() {
    local build_type="$1"
    local cmake_args="$2"
    
    log_info "配置项目 (构建类型: $build_type)..."
    
    local cmake_cmd="cmake"
    cmake_cmd="$cmake_cmd -DCMAKE_BUILD_TYPE=$build_type"
    cmake_cmd="$cmake_cmd -DCMAKE_EXPORT_COMPILE_COMMANDS=ON"  # 生成compile_commands.json
    
    if [ -n "$cmake_args" ]; then
        cmake_cmd="$cmake_cmd $cmake_args"
    fi
    
    cmake_cmd="$cmake_cmd .."
    
    if [ "$VERBOSE" = true ]; then
        log_info "执行: $cmake_cmd"
    fi
    
    eval $cmake_cmd
    log_success "项目配置完成"
}

# 编译项目
build_project() {
    local make_args="$1"
    
    log_info "编译项目..."
    
    # 获取CPU核心数
    local num_cores=$(nproc)
    local make_cmd="make -j$num_cores"
    
    if [ -n "$make_args" ]; then
        make_cmd="$make_cmd $make_args"
    fi
    
    if [ "$VERBOSE" = true ]; then
        make_cmd="$make_cmd VERBOSE=1"
        log_info "执行: $make_cmd"
    fi
    
    eval $make_cmd
    log_success "项目编译完成"
}

# 运行测试
run_tests() {
    log_info "运行测试..."
    
    if [ ! -f "./OpenExoRPi" ]; then
        log_error "可执行文件不存在，请先构建项目"
        exit 1
    fi
    
    # 检查是否有root权限
    if [ "$EUID" -ne 0 ]; then
        log_warning "测试需要root权限，尝试使用sudo..."
        sudo ./OpenExoRPi --test
    else
        ./OpenExoRPi --test
    fi
    
    log_success "测试完成"
}

# 安装项目
install_project() {
    log_info "安装项目到系统..."
    
    if [ "$EUID" -ne 0 ]; then
        log_warning "安装需要root权限，尝试使用sudo..."
        sudo make install
    else
        make install
    fi
    
    # 创建systemd服务文件
    create_systemd_service
    
    log_success "项目安装完成"
}

# 创建systemd服务
create_systemd_service() {
    log_info "创建systemd服务..."
    
    local service_file="/etc/systemd/system/openexo.service"
    
    cat > /tmp/openexo.service << EOF
[Unit]
Description=OpenExo Exoskeleton Control System
After=network.target openexo-can.service
Requires=openexo-can.service

[Service]
Type=simple
User=root
WorkingDirectory=/usr/local/bin
ExecStart=/usr/local/bin/OpenExoRPi
Restart=always
RestartSec=5
StandardOutput=journal
StandardError=journal

[Install]
WantedBy=multi-user.target
EOF

    if [ "$EUID" -ne 0 ]; then
        sudo mv /tmp/openexo.service "$service_file"
        sudo systemctl daemon-reload
        sudo systemctl enable openexo.service
    else
        mv /tmp/openexo.service "$service_file"
        systemctl daemon-reload
        systemctl enable openexo.service
    fi
    
    log_success "systemd服务已创建并启用"
}

# 显示构建信息
show_build_info() {
    log_info "构建信息:"
    echo "  项目根目录: $PROJECT_ROOT"
    echo "  构建目录: $BUILD_DIR"
    echo "  构建类型: $BUILD_TYPE"
    echo "  详细输出: $VERBOSE"
    echo ""
}

# 显示构建结果
show_build_result() {
    log_success "构建完成!"
    echo ""
    echo "可执行文件位置: $BUILD_DIR/OpenExoRPi"
    echo ""
    echo "运行命令:"
    echo "  测试模式: sudo $BUILD_DIR/OpenExoRPi --test"
    echo "  正常运行: sudo $BUILD_DIR/OpenExoRPi"
    echo ""
    
    if [ -f "$BUILD_DIR/OpenExoRPi" ]; then
        local file_size=$(du -h "$BUILD_DIR/OpenExoRPi" | cut -f1)
        echo "文件大小: $file_size"
        
        # 显示依赖库
        echo ""
        echo "依赖库:"
        ldd "$BUILD_DIR/OpenExoRPi" 2>/dev/null | head -10 || true
    fi
}

# 主函数
main() {
    # 默认参数
    BUILD_TYPE="Release"
    CLEAN=false
    RUN_TESTS=false
    INSTALL=false
    VERBOSE=false
    CMAKE_ARGS=""
    MAKE_ARGS=""
    
    # 解析命令行参数
    while [[ $# -gt 0 ]]; do
        case $1 in
            -h|--help)
                show_help
                exit 0
                ;;
            -c|--clean)
                CLEAN=true
                shift
                ;;
            -d|--debug)
                BUILD_TYPE="Debug"
                shift
                ;;
            -r|--release)
                BUILD_TYPE="Release"
                shift
                ;;
            -t|--test)
                RUN_TESTS=true
                shift
                ;;
            -i|--install)
                INSTALL=true
                shift
                ;;
            -v|--verbose)
                VERBOSE=true
                shift
                ;;
            --cmake-args)
                CMAKE_ARGS="$2"
                shift 2
                ;;
            --make-args)
                MAKE_ARGS="$2"
                shift 2
                ;;
            *)
                log_error "未知参数: $1"
                show_help
                exit 1
                ;;
        esac
    done
    
    # 显示构建信息
    show_build_info
    
    # 检查依赖
    check_dependencies
    
    # 清理构建目录（如果需要）
    if [ "$CLEAN" = true ]; then
        clean_build
    fi
    
    # 创建构建目录
    create_build_dir
    
    # 配置项目
    configure_project "$BUILD_TYPE" "$CMAKE_ARGS"
    
    # 编译项目
    build_project "$MAKE_ARGS"
    
    # 运行测试（如果需要）
    if [ "$RUN_TESTS" = true ]; then
        run_tests
    fi
    
    # 安装项目（如果需要）
    if [ "$INSTALL" = true ]; then
        install_project
    fi
    
    # 显示构建结果
    show_build_result
}

# 运行主函数
main "$@"
