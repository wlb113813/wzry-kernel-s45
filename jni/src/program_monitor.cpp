#include "program_monitor.h"
#include <string>
#include <fstream>
#include <iostream>

// 全局变量定义
volatile bool g_user_exit_flag = false;
volatile bool g_monitor_enabled = false;

// 静态成员变量定义
bool ProgramMonitor::monitor_initialized_ = false;

bool ProgramMonitor::Initialize() {
    if (monitor_initialized_) {
        return true;
    }
    
    if (!runtime_paths::EnsureRuntimeDirectories()) {
        return false;
    }

    // 创建重启脚本
    if (!CreateRestartScript()) {
        return false;
    }
    
    // 写入初始状态
    WriteStatus("RUNNING");
    
    monitor_initialized_ = true;
    return true;
}

bool ProgramMonitor::StartBackgroundMonitor() {
    if (!monitor_initialized_) {
        if (!Initialize()) {
            return false;
        }
    }
    
    pid_t monitor_pid = fork();
    if (monitor_pid == 0) {
        // 子进程：独立监控进程
        setsid(); // 创建新会话，脱离父进程控制
        BackgroundMonitorProcess();
        exit(0);
    } else if (monitor_pid > 0) {
        // 父进程：继续正常执行
        g_monitor_enabled = true;
        return true;
    } else {
        // fork失败
        return false;
    }
}

void ProgramMonitor::SetUserExit() {
    g_user_exit_flag = true;
    WriteStatus("USER_EXIT");
}

void ProgramMonitor::Cleanup() {
    g_monitor_enabled = false;
    remove(runtime_paths::StatusFile().c_str());
    remove(runtime_paths::RestartScript().c_str());
}

std::string ProgramMonitor::GetProgramPath() {
    char path[1024];
    ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (len != -1) {
        path[len] = '\0';
        return std::string(path);
    }
    return "";
}

bool ProgramMonitor::CreateRestartScript() {
    if (!runtime_paths::EnsureRuntimeDirectories()) {
        return false;
    }

    std::string program_path = GetProgramPath();
    if (program_path.empty()) {
        return false;
    }
    
    const std::string restart_script = runtime_paths::RestartScript();
    std::ofstream script(restart_script);
    if (!script.is_open()) {
        return false;
    }
    
    script << "#!/system/bin/sh\n";
    script << "sleep 1\n";
    script << "cd \"$(dirname \"" << program_path << "\")\"\n";
    script << "nohup \"" << program_path << "\" &\n";
    script << "exit 0\n";
    script.close();
    
    chmod(restart_script.c_str(), 0755);
    return true;
}

void ProgramMonitor::WriteStatus(const char* status) {
    if (!runtime_paths::EnsureRuntimeDirectories()) {
        return;
    }

    // 异步写入，避免阻塞主程序
    pid_t writer_pid = fork();
    if (writer_pid == 0) {
        // 子进程负责写入
        std::ofstream file(runtime_paths::StatusFile());
        if (file.is_open()) {
            file << status << ":" << getpid() << ":" << time(nullptr) << std::endl;
            file.close();
        }
        exit(0);
    }
    // 父进程继续执行，不等待写入完成
}

void ProgramMonitor::BackgroundMonitorProcess() {
    pid_t main_pid = getppid(); // 获取父进程（主程序）PID
    
    while (true) {
        sleep(3); // 每3秒检查一次
        
        // 检查主程序是否还在运行
        if (!IsProgramRunning(main_pid)) {
            // 主程序已退出，检查退出原因
            std::string status = ReadStatus();
            
            if (status.find("USER_EXIT") == std::string::npos) {
                // 不是用户主动退出，执行重启
                RestartProgram();
            }
            break;
        }
    }
}

void ProgramMonitor::RestartProgram() {
    // 执行重启脚本
    const std::string restart_script = runtime_paths::RestartScript();
    system(restart_script.c_str());
}

std::string ProgramMonitor::ReadStatus() {
    std::ifstream file(runtime_paths::StatusFile());
    if (!file.is_open()) {
        return "";
    }
    
    std::string line;
    std::getline(file, line);
    file.close();
    return line;
}

bool ProgramMonitor::IsProgramRunning(pid_t pid) {
    if (pid <= 0) {
        return false;
    }
    
    // 发送信号0检查进程是否存在
    int result = kill(pid, 0);
    return (result == 0);
}

// 轻量化便捷函数
void StartLightweightMonitor() {
    ProgramMonitor::Initialize();
    ProgramMonitor::StartBackgroundMonitor();
}

void StopLightweightMonitor() {
    ProgramMonitor::SetUserExit();
} 
