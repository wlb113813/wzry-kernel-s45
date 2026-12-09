#include "../../include/My_Utils/ProcessHide.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <cstdlib>
#include <sys/stat.h>
#include <sys/mount.h>
#include <errno.h>
#include <string.h>
#include <vector>
#include <algorithm>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>
#include <cctype>

// 静态成员变量定义
std::vector<pid_t> ProcessHider::hidden_processes;

// 检测是否是红魔努比亚手机
bool ProcessHider::isRedMagicOrNubiaDevice() {
    // 检查系统属性的函数
    auto getProperty = [](const std::string& prop) -> std::string {
        std::string command = "getprop " + prop + " 2>/dev/null";
        FILE* pipe = popen(command.c_str(), "r");
        if (!pipe) return "";
        
        char buffer[256];
        std::string result;
        while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            result += buffer;
        }
        pclose(pipe);
        
        // 去除换行符
        if (!result.empty() && result.back() == '\n') {
            result.pop_back();
        }
        return result;
    };
    
    // 获取设备品牌和型号信息
    std::string brand = getProperty("ro.product.brand");
    std::string manufacturer = getProperty("ro.product.manufacturer");
    std::string model = getProperty("ro.product.model");
    std::string name = getProperty("ro.product.name");
    
    // 转换为小写进行比较
    std::transform(brand.begin(), brand.end(), brand.begin(), ::tolower);
    std::transform(manufacturer.begin(), manufacturer.end(), manufacturer.begin(), ::tolower);
    std::transform(model.begin(), model.end(), model.begin(), ::tolower);
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    
    // 检查是否包含红魔或努比亚的标识
    return (brand.find("redmagic") != std::string::npos ||
            brand.find("nubia") != std::string::npos ||
            manufacturer.find("redmagic") != std::string::npos ||
            manufacturer.find("nubia") != std::string::npos ||
            model.find("redmagic") != std::string::npos ||
            model.find("nubia") != std::string::npos ||
            name.find("redmagic") != std::string::npos ||
            name.find("nubia") != std::string::npos);
}

// 获取当前进程PID
pid_t ProcessHider::getCurrentPid() {
    return getpid();
}

// 检查是否具有root权限
bool ProcessHider::hasRootPermission() {
    return geteuid() == 0;
}

// 执行系统命令
int ProcessHider::executeCommand(const std::string& command) {
    // 静默执行命令，重定向输出到/dev/null
    std::string silent_command = command + " >/dev/null 2>&1";
    return system(silent_command.c_str());
}

// 创建欺骗目录结构
bool ProcessHider::createSpoofDirectory(const std::string& spoof_path) {
    // 创建主目录
    if (mkdir(spoof_path.c_str(), 0755) != 0 && errno != EEXIST) {
        return false;
    }
    
    // 创建fd子目录（模拟进程的文件描述符目录）
    std::string fd_path = spoof_path + "/fd";
    if (mkdir(fd_path.c_str(), 0755) != 0 && errno != EEXIST) {
        return false;
    }
    
    // 创建task子目录（模拟进程的任务目录）
    std::string task_path = spoof_path + "/task";
    if (mkdir(task_path.c_str(), 0755) != 0 && errno != EEXIST) {
        return false;
    }
    
    // 创建net子目录（模拟进程的网络目录）
    std::string net_path = spoof_path + "/net";
    if (mkdir(net_path.c_str(), 0755) != 0 && errno != EEXIST) {
        return false;
    }
    
    return true;
}

// 执行mount命令
bool ProcessHider::executeMountCommand(const std::string& spoof_path, pid_t pid) {
    std::stringstream mount_cmd;
    mount_cmd << "mount -o bind " << spoof_path << " /proc/" << pid;
    
    int result = executeCommand(mount_cmd.str());
    return result == 0;
}

// 执行umount命令
bool ProcessHider::executeUmountCommand(pid_t pid) {
    std::stringstream umount_cmd;
    umount_cmd << "umount /proc/" << pid;
    
    int result = executeCommand(umount_cmd.str());
    return result == 0;
}

// 检查mount状态
bool ProcessHider::checkMountStatus(pid_t pid) {
    std::ifstream mounts("/proc/mounts");
    if (!mounts.is_open()) {
        return false;
    }
    
    std::string line;
    std::string target = "/proc/" + std::to_string(pid);
    
    while (std::getline(mounts, line)) {
        if (line.find(target) != std::string::npos) {
            return true;
        }
    }
    
    return false;
}

// 隐藏指定PID的进程
bool ProcessHider::hideProcess(pid_t pid, const std::string& mount_base_dir) {
    // 检测是否是红魔努比亚手机，如果是则不进行进程隐藏
    if (isRedMagicOrNubiaDevice()) {
        return false; // 红魔努比亚设备不使用进程隐藏
    }
    
    // 检查root权限
    if (!hasRootPermission()) {
        // 静默失败，不输出错误信息
        return false;
    }
    
    // 检查进程是否已经被隐藏
    if (isProcessHidden(pid)) {
        return true; // 已经隐藏了
    }
    
    // 创建欺骗目录
    std::string spoof_path = mount_base_dir + "/spoof_" + std::to_string(pid);
    if (!createSpoofDirectory(spoof_path)) {
        return false;
    }
    
    // 执行mount命令
    if (!executeMountCommand(spoof_path, pid)) {
        return false;
    }
    
    // 记录隐藏的进程
    hidden_processes.push_back(pid);
    
    return true;
}

// 隐藏当前进程
bool ProcessHider::hideCurrentProcess(const std::string& mount_base_dir) {
    pid_t current_pid = getCurrentPid();
    return hideProcess(current_pid, mount_base_dir);
}

// 恢复进程显示
bool ProcessHider::restoreProcess(pid_t pid) {
    // 检查root权限
    if (!hasRootPermission()) {
        return false;
    }
    
    // 检查进程是否被隐藏
    if (!isProcessHidden(pid)) {
        return true; // 进程没有被隐藏
    }
    
    // 执行umount命令
    if (!executeUmountCommand(pid)) {
        return false;
    }
    
    // 从隐藏列表中移除
    auto it = std::find(hidden_processes.begin(), hidden_processes.end(), pid);
    if (it != hidden_processes.end()) {
        hidden_processes.erase(it);
    }
    
    return true;
}

// 检查进程是否被隐藏
bool ProcessHider::isProcessHidden(pid_t pid) {
    return checkMountStatus(pid);
}

// 删除目录及其内容
bool ProcessHider::removeDirectory(const std::string& dir_path) {
    DIR* dir = opendir(dir_path.c_str());
    if (dir == nullptr) {
        return false;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        std::string full_path = dir_path + "/" + entry->d_name;
        struct stat st;
        if (stat(full_path.c_str(), &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                removeDirectory(full_path);
            } else {
                unlink(full_path.c_str());
            }
        }
    }
    
    closedir(dir);
    return rmdir(dir_path.c_str()) == 0;
}

// 查找并清理所有相关挂载点
void ProcessHider::findAndCleanupMounts(const std::string& mount_base_dir) {
    std::ifstream mounts("/proc/mounts");
    if (!mounts.is_open()) {
        return;
    }
    
    std::vector<std::string> mount_points_to_cleanup;
    std::string line;
    
    while (std::getline(mounts, line)) {
        // 查找包含我们基础目录的挂载点
        if (line.find(mount_base_dir) != std::string::npos && line.find("/proc/") != std::string::npos) {
            std::istringstream iss(line);
            std::string source, target;
            iss >> source >> target;
            
            // 如果目标是/proc/下的目录，添加到清理列表
            if (target.find("/proc/") == 0) {
                mount_points_to_cleanup.push_back(target);
            }
        }
    }
    
    // 清理找到的挂载点
    for (const std::string& mount_point : mount_points_to_cleanup) {
        std::string umount_cmd = "umount " + mount_point;
        executeCommand(umount_cmd);
    }
}

// 清理所有欺骗目录
void ProcessHider::cleanupSpoofDirectories(const std::string& mount_base_dir) {
    DIR* dir = opendir(mount_base_dir.c_str());
    if (dir == nullptr) {
        return;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (strncmp(entry->d_name, "spoof_", 6) == 0) {
            std::string spoof_path = mount_base_dir + "/" + entry->d_name;
            removeDirectory(spoof_path);
        }
    }
    
    closedir(dir);
}

// 清理挂载点
void ProcessHider::cleanupMountPoints() {
    // 清理所有可能的/proc/挂载点
    std::ifstream mounts("/proc/mounts");
    if (!mounts.is_open()) {
        return;
    }
    
    std::vector<std::string> proc_mounts;
    std::string line;
    
    while (std::getline(mounts, line)) {
        if (line.find("/proc/") != std::string::npos && line.find("bind") != std::string::npos) {
            std::istringstream iss(line);
            std::string source, target;
            iss >> source >> target;
            
            // 检查是否是数字目录（进程ID）
            std::string proc_id = target.substr(6); // 去掉"/proc/"
            bool is_numeric = !proc_id.empty() && std::all_of(proc_id.begin(), proc_id.end(), ::isdigit);
            
            if (is_numeric) {
                proc_mounts.push_back(target);
            }
        }
    }
    
    // 卸载找到的挂载点
    for (const std::string& mount_point : proc_mounts) {
        executeCommand("umount " + mount_point);
    }
}

// 清理启动时的相关文件
void ProcessHider::cleanupStartupFiles(const std::string& mount_base_dir) {
    // 1. 清理挂载点
    cleanupMountPoints();
    
    // 2. 查找并清理相关挂载
    findAndCleanupMounts(mount_base_dir);
    
    // 3. 清理欺骗目录
    cleanupSpoofDirectories(mount_base_dir);
    
    // 4. 清理可能的临时文件
    std::vector<std::string> temp_files = {
        "/tmp/spoof_*",
        "/data/local/tmp/spoof_*",
        mount_base_dir + "/spoof_*"
    };
    
    for (const std::string& pattern : temp_files) {
        executeCommand("rm -rf " + pattern);
    }
    
    // 5. 清理隐藏进程列表
    hidden_processes.clear();
}

// 清理所有隐藏的进程
void ProcessHider::cleanupAllHiddenProcesses() {
    // 恢复所有记录的隐藏进程
    for (pid_t pid : hidden_processes) {
        executeUmountCommand(pid);
    }
    
    // 清空隐藏列表
    hidden_processes.clear();
    
    // 执行完整的启动清理
    cleanupStartupFiles();
}

// 便捷函数实现
namespace ProcessHide {
    bool hideMe(const std::string& mount_base_dir) {
        return ProcessHider::hideCurrentProcess(mount_base_dir);
    }
    
    bool restoreMe() {
        return ProcessHider::restoreProcess(ProcessHider::getCurrentPid());
    }
    
    bool amIHidden() {
        return ProcessHider::isProcessHidden(ProcessHider::getCurrentPid());
    }
    
    void cleanupOnStartup(const std::string& mount_base_dir) {
        ProcessHider::cleanupStartupFiles(mount_base_dir);
    }
} 