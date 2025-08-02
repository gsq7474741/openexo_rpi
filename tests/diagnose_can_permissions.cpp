/*
 * CAN权限诊断程序
 * 专门诊断CAN_HAL的system()调用权限问题
 */

#include <iostream>
#include <cstdlib>
#include <string>
#include <cstdint>
#include <unistd.h>
#include <sys/wait.h>

class CANPermissionDiagnoser {
private:
    std::string interface_name;
    uint32_t bitrate;
    
public:
    CANPermissionDiagnoser(const std::string& interface = "can0", uint32_t br = 500000) 
        : interface_name(interface), bitrate(br) {}
    
    // 测试system()调用的详细结果
    bool testSystemCalls() {
        std::cout << "\n=== 测试system()调用权限 ===" << std::endl;
        
        // 1. 测试配置波特率命令
        std::string bitrate_cmd = "sudo ip link set " + interface_name + " type can bitrate " + std::to_string(bitrate);
        std::cout << "执行命令: " << bitrate_cmd << std::endl;
        
        int result = system(bitrate_cmd.c_str());
        int exit_status = WEXITSTATUS(result);
        
        std::cout << "system()返回值: " << result << std::endl;
        std::cout << "退出状态: " << exit_status << std::endl;
        
        if (result != 0) {
            std::cout << "❌ 配置波特率命令失败" << std::endl;
            if (exit_status == 127) {
                std::cout << "  原因: 命令未找到或shell执行失败" << std::endl;
            } else if (exit_status == 1) {
                std::cout << "  原因: 权限不足或设备忙" << std::endl;
            }
            return false;
        } else {
            std::cout << "✅ 配置波特率命令成功" << std::endl;
        }
        
        // 2. 测试启动接口命令
        std::string up_cmd = "sudo ip link set " + interface_name + " up";
        std::cout << "\n执行命令: " << up_cmd << std::endl;
        
        result = system(up_cmd.c_str());
        exit_status = WEXITSTATUS(result);
        
        std::cout << "system()返回值: " << result << std::endl;
        std::cout << "退出状态: " << exit_status << std::endl;
        
        if (result != 0) {
            std::cout << "❌ 启动接口命令失败" << std::endl;
            if (exit_status == 127) {
                std::cout << "  原因: 命令未找到或shell执行失败" << std::endl;
            } else if (exit_status == 1) {
                std::cout << "  原因: 权限不足或设备问题" << std::endl;
            }
            return false;
        } else {
            std::cout << "✅ 启动接口命令成功" << std::endl;
        }
        
        return true;
    }
    
    // 检查当前用户权限
    bool checkUserPermissions() {
        std::cout << "\n=== 检查用户权限 ===" << std::endl;
        
        // 检查当前用户ID
        uid_t uid = getuid();
        uid_t euid = geteuid();
        
        std::cout << "当前用户ID: " << uid << std::endl;
        std::cout << "有效用户ID: " << euid << std::endl;
        
        if (uid == 0) {
            std::cout << "✅ 当前以root用户运行" << std::endl;
            return true;
        } else {
            std::cout << "⚠️  当前以普通用户运行" << std::endl;
            
            // 检查sudo配置
            int result = system("sudo -n true 2>/dev/null");
            if (result == 0) {
                std::cout << "✅ sudo无密码配置正确" << std::endl;
                return true;
            } else {
                std::cout << "❌ sudo需要密码或配置有问题" << std::endl;
                std::cout << "  建议: 配置sudo无密码或以root用户运行程序" << std::endl;
                return false;
            }
        }
    }
    
    // 验证接口状态变化
    bool verifyInterfaceStateChange() {
        std::cout << "\n=== 验证接口状态变化 ===" << std::endl;
        
        // 检查初始状态
        std::cout << "检查初始状态..." << std::endl;
        std::string check_cmd = "ip link show " + interface_name + " | grep -q 'state UP'";
        int initial_state = system(check_cmd.c_str());
        
        if (initial_state == 0) {
            std::cout << "初始状态: UP" << std::endl;
        } else {
            std::cout << "初始状态: DOWN" << std::endl;
        }
        
        // 尝试启动接口
        std::cout << "尝试启动接口..." << std::endl;
        std::string up_cmd = "sudo ip link set " + interface_name + " up";
        int up_result = system(up_cmd.c_str());
        
        // 检查最终状态
        std::cout << "检查最终状态..." << std::endl;
        int final_state = system(check_cmd.c_str());
        
        if (initial_state != 0 && final_state == 0) {
            std::cout << "✅ 接口状态成功从DOWN变为UP" << std::endl;
            return true;
        } else if (initial_state == 0 && final_state == 0) {
            std::cout << "✅ 接口保持UP状态" << std::endl;
            return true;
        } else if (initial_state != 0 && final_state != 0) {
            std::cout << "❌ 接口状态未能从DOWN变为UP" << std::endl;
            std::cout << "  system()返回值: " << up_result << std::endl;
            return false;
        } else {
            std::cout << "⚠️  接口状态变化异常" << std::endl;
            return false;
        }
    }
    
    // 运行所有诊断
    bool runAllDiagnostics() {
        std::cout << "=== CAN权限诊断程序 ===" << std::endl;
        std::cout << "接口: " << interface_name << std::endl;
        std::cout << "波特率: " << bitrate << std::endl;
        
        bool permissions_ok = checkUserPermissions();
        bool system_calls_ok = testSystemCalls();
        bool state_change_ok = verifyInterfaceStateChange();
        
        std::cout << "\n=== 诊断结果 ===" << std::endl;
        std::cout << "权限检查: " << (permissions_ok ? "✅ 通过" : "❌ 失败") << std::endl;
        std::cout << "system()调用: " << (system_calls_ok ? "✅ 通过" : "❌ 失败") << std::endl;
        std::cout << "状态变化验证: " << (state_change_ok ? "✅ 通过" : "❌ 失败") << std::endl;
        
        if (permissions_ok && system_calls_ok && state_change_ok) {
            std::cout << "\n✅ CAN HAL应该能够正常操作CAN接口" << std::endl;
        } else {
            std::cout << "\n❌ CAN HAL无法正常操作CAN接口，存在权限或配置问题" << std::endl;
            
            if (!permissions_ok) {
                std::cout << "\n建议解决方案:" << std::endl;
                std::cout << "1. 以root用户运行: sudo ./your_program" << std::endl;
                std::cout << "2. 配置sudo无密码: 在/etc/sudoers中添加: your_user ALL=(ALL) NOPASSWD: /sbin/ip" << std::endl;
                std::cout << "3. 将用户添加到相关组: sudo usermod -a -G dialout,netdev your_user" << std::endl;
            }
        }
        
        return permissions_ok && system_calls_ok && state_change_ok;
    }
};

int main(int argc, char* argv[]) {
    std::string interface = "can0";
    uint32_t bitrate = 500000;
    
    if (argc > 1) {
        interface = argv[1];
    }
    if (argc > 2) {
        bitrate = std::stoul(argv[2]);
    }
    
    CANPermissionDiagnoser diagnoser(interface, bitrate);
    bool success = diagnoser.runAllDiagnostics();
    
    return success ? 0 : -1;
}
