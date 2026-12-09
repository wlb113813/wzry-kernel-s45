/**
 * @file safe.cpp
 * @brief 安全系统相关功能的实现
 *
 * 该文件包含了安全系统的初始化、防调试检测、端口检测、进程状态检测等功能的实现。
 */

#include "safe.hpp"
#include "anti_ida.h" // 添加反IDA分析头文件，包含ULTIMATE_OBFUSCATE宏
#include "../include/ImGui/obfuscate.h" // 添加AY_OBFUSCATE宏定义
#include <sys/ptrace.h>
#include <unistd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/mman.h>
#include <string.h>
#include <pthread.h>
#include <sys/time.h>
#include <dirent.h>  // 目录操作相关函数
#include <sys/types.h>  // 定义了一些基本数据类型，如 `pid_t`
#include <iostream>
#include <cstring>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h> // 添加这一行以包含open函数的声明
#include <fstream>
#include <sys/stat.h>
#include <errno.h>
#include <string>
#include <fstream>

#include <iostream>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <elf.h>
#include <sys/mman.h>
#include <fcntl.h>


#include <iostream>
#include <string>
#include <cstdlib>
#include <algorithm>

#include <cmath> 
#include <iostream>
#include <vector>
#include <cmath>
#include <cstring>
#include <unistd.h>
#include <sys/mman.h>


#include <cstdio>
#include <unistd.h> // For close()
#include <chrono>   // For timing
#include <thread>   // For sleep
// 全局变量

// 关闭编译器优化
#pragma clang optimize off

#define MAC_ADDRESS_PATH "/sys/class/net/wlan0/address"
#define ERROR_MSG (char*)"ERROR"


std::string xsafe_memory_class_safe_server = "192.168.101.110";// 服务器 用于crc校验
const int SERVER_PORT = 10012;// 服务器的端口


int p[NUM_MODULES] = {0};

// 初始化安全系统
void init_safe_system() {
    for (int i = 0; i < NUM_MODULES; ++i) {
        p[i] = 0;
    }
}

// 初始化标志
int asmcode_exit_init = 0;

// 定义加密的 svc_exit_asm_code
static uint8_t svc_exit_asm_code[] = {
    0xA8 ^ 0xFF, 0x0B ^ 0xFF, 0x80 ^ 0xFF, 0xD2 ^ 0xFF, // MOV X8, #0x5D
    0xE0 ^ 0xFF, 0x03 ^ 0xFF, 0x00 ^ 0xFF, 0xAA ^ 0xFF, // MOV X0, X0
    0x01 ^ 0xFF, 0x00 ^ 0xFF, 0x00 ^ 0xFF, 0xD4 ^ 0xFF, // SVC #0
    0xC0 ^ 0xFA, 0x03 ^ 0xFB, 0x5F ^ 0xFC, 0xD6 ^ 0xFD  // RET - Modified last 4 bytes mask for demonstration
};

// 动态初始化并执行 syscall exit 的函数
__attribute__((optnone)) void asmcode_exit(int error_code) {
    static void (*exit_func)(int) = NULL;

    if (__sync_bool_compare_and_swap(&asmcode_exit_init, 0, 1)) {
        // Decryption loop for the first 12 bytes
        for (int i = 0; i < 12; i++) {
            svc_exit_asm_code[i] ^= 0xFF;
        }
        // Decryption for the last 4 bytes with different masks
        svc_exit_asm_code[12] ^= 0xFA;
        svc_exit_asm_code[13] ^= 0xFB;
        svc_exit_asm_code[14] ^= 0xFC;
        svc_exit_asm_code[15] ^= 0xFD;

        size_t page_size = sysconf(_SC_PAGESIZE);
        void *exec_mem = mmap(NULL, page_size, PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (exec_mem == MAP_FAILED) {
            perror("mmap failed");
            exit(EXIT_FAILURE);
        }

        memcpy(exec_mem, svc_exit_asm_code, sizeof(svc_exit_asm_code));
        exit_func = (void (*)(int))exec_mem;
    }

    if (exit_func) {
        exit_func(error_code);
    }
}



// 动态执行阶段的保护class
// TODO 等待测试
// 新增代码 - 安全检测类
// REMOVED: Redefinition of class SecuritySDK {}

// SecuritySDK method implementations (should follow the include of safe.hpp)

// 计算CRC32校验和
uint32_t SecuritySDK::crc32(const void *data, size_t length) {
    uint32_t crc = 0xFFFFFFFF;
    const uint8_t *bytes = (const uint8_t *)data;

    for (size_t i = 0; i < length; i++) {
        crc ^= bytes[i];
        for (int j = 0; j < 8; j++) {
            crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
        }
    }

    return ~crc;
}

// 获取text段内存范围
std::pair<uintptr_t, uintptr_t> SecuritySDK::get_text_section() {
    uintptr_t self_addr;
    // 使用内联汇编获取当前函数地址
    __asm__ volatile (
        "adr %0, ." 
        : "=r" (self_addr)
    );

    FILE* maps = fopen("/proc/self/maps", "r");
    if (!maps) {
        // Error opening the maps file
        return {0, 0};
    }

    char line[256];
    // 2. 逐行读取 maps 文件
    while (fgets(line, sizeof(line), maps)) {
        uintptr_t start, end;
        // 3. 从每行中解析内存区域的起始和结束地址
        // %lx is used for reading a hexadecimal unsigned long
        if (sscanf(line, "%lx-%lx", &start, &end) == 2) {
            // 4. 检查自身的地址是否在这个内存区域内
            // A memory range [start, end) includes start but excludes end
            if (self_addr >= start && self_addr < end) {
                // Found the memory block containing this function
                fclose(maps); // Close the file before returning
                return {start, end};
            }
        }
    }
    
    // 5. 如果循环结束仍未找到 (这非常不可能发生，除非 maps 文件有问题)
    fclose(maps); // Close the file
    return {0, 0}; // Containing block not found
}

// 检查内存页是否被读取
void* SecuritySDK::mincore_checker(void* arg) {
    auto params = (std::pair<void*, size_t>*)arg;
    void* addr = params->first;
    size_t length = params->second;
    unsigned char vec = 0;

    while (true) {
        // Check mincore result and errno carefully
        int result = mincore(addr, length, &vec);
        if (result == 0) {
            if (vec & 0x01) { // 页面被访问
                 asmcode_exit(0);
            }
        } else {
            // Handle potential errors other than success
            // perror("mincore failed in checker thread"); // Optional: for debugging
            if (errno != EAGAIN) { // EAGAIN might be transient, other errors are more serious
                 asmcode_exit(errno); // Exit with error code
            }
        }
        sleep(1);
    }
    return nullptr;
}

// 初始化函数
void SecuritySDK::init(const std::string &key, void (*func_ptr)()) {
    this->sskey = key;  // 存储密钥
    main_func_ptr = func_ptr;
    
}

// 计算并校验CRC
int SecuritySDK::crc_marx() {
    const char* SSKEY = this->sskey.c_str();// 获取密钥

    auto text_section = get_text_section();
   
    if (text_section.first == 0 || text_section.second == 0) {
        return -1;
    }

    uint32_t crc = crc32((void*)text_section.first,
                           text_section.second - text_section.first);

    printf("CRC: %08x\n", crc);

    int sock = 0;
    struct sockaddr_in serv_addr;

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("Socket creation error\n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(SERVER_PORT);

    if (inet_pton(AF_INET, xsafe_memory_class_safe_server.c_str(), &serv_addr.sin_addr) <= 0) {
        printf("Invalid address/ Address not supported\n");
        close(sock);
        return -1;
    }

    if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("Connection failed\n");
        close(sock);
        return -1;
    }

    char message[64];
    snprintf(message, sizeof(message), "%s|crc|%08x", SSKEY, crc);
    send(sock, message, strlen(message), 0);
    printf("Sent: %s\n", message);

    char buffer[2];
    int valread = recv(sock, buffer, 1, 0);
    if (valread > 0) {
        buffer[1] = '\0';
        printf("Received: %s\n", buffer);
        if (strcmp(buffer, "1") == 0) {
            close(sock);
            return 0; // 校验成功
        } else if (strcmp(buffer, "2") == 0) {
            close(sock);
            return -2; // 校验失败
        } else {
            printf("Received unexpected response: %s\n", buffer);
            close(sock);
            return -1;
        }
    } else if (valread == 0) {
        printf("Connection closed\n");
    } else {
        printf("recv failed\n");
    }

    close(sock);
    return -1;
}

// 内联Hook检测
bool SecuritySDK::Anti_inline_Hook(void (*func_ptr)()) {
    void* target = func_ptr ? (void*)func_ptr : (void*)main_func_ptr;

    if (!target) {
        // Handle case where target function pointer is not set
        // Optional: log error or return a specific value
        return false;
    }

    // Ensure target address is valid and aligned before dereferencing
    if ((uintptr_t)target % 4 != 0) {
        // Address is not aligned for instruction read
         asmcode_exit(0); // 取决于你的错误处理机制
     
        return false;
    }

    uint32_t first_insn = *(uint32_t*)target;

    // 检查是否是 SUB SP, SP, #offset (小端序)
    if (((first_insn >> 24) & 0xFF) == 0xD1 &&
        (((first_insn >> 5) & 0x1F) == 0x1F) &&
        ((first_insn & 0x1F) == 0x1F)) {

        return true; // 认为这是正常的函数开头
    }

    // 检查是否是 STP x29, x30, [sp, #-offset]! (小端序)
    uint32_t expected_stp_le = 0xA9807BFD; // 小端序的 FD7B80A9
    if (first_insn == expected_stp_le) {
     
        return true; // 认为这是正常的函数开头
    }


    return false; // 如果都不是预期的开头，则认为是 Hook
}

// 防止库注入
void SecuritySDK::Anti_Path_LIBinject() {
    const char* ld_preload = getenv("LD_PRELOAD");
    const char* ld_library_path = getenv("LD_LIBRARY_PATH");


    bool ld_preload_ok = false;
    if (ld_preload == nullptr || std::string(ld_preload).empty() || std::string(ld_preload) == "/data/data/com.termux/files/usr/lib/libtermux-exec.so") {
        ld_preload_ok = true;
    } else {

    }

    bool ld_library_path_ok = false;
    if (ld_preload_ok) {
        if (ld_library_path == nullptr || std::string(ld_library_path).empty()) {
            ld_library_path_ok = true;

        } else {
      
        }
    } else {
        if (ld_library_path != nullptr && std::string(ld_library_path).find("bin.mt.plus/files/term/lib") != std::string::npos) {
            ld_library_path_ok = true;
          
        } else if (ld_library_path == nullptr || std::string(ld_library_path).empty()) {
            ld_library_path_ok = true;
 
        } else {
    
        }
    }

    if (!(ld_preload_ok && ld_library_path_ok)) {

        // 在实际 SDK 中，这里会调用 asmcode_exit(0) 或进行其他安全处理
        // exit(1); // 用于测试，实际 SDK 中请替换为 asmcode_exit(0)
        asmcode_exit(0);
    } else {
 
    }
}


// 内存页访问检测
void SecuritySDK::Anti_Memory_Mincore (void* addr, size_t length) {

    if (addr == nullptr || length == 0) {

        return;
    }

    long page_size = sysconf(_SC_PAGESIZE);
    if (page_size == -1) {

         return;
    }


    // 向下对齐起始地址到页面边界
    uintptr_t start_addr_val = reinterpret_cast<uintptr_t>(addr);
    uintptr_t aligned_addr_val = start_addr_val & ~(static_cast<uintptr_t>(page_size) - 1);
    void* aligned_addr = reinterpret_cast<void*>(aligned_addr_val);

    // 计算从对齐地址开始需要覆盖原始区域的总长度
    size_t offset_in_first_page = start_addr_val - aligned_addr_val;
    size_t total_length = length + offset_in_first_page;

    // 计算需要检查的页面数量 (向上取整)
    size_t num_pages = (total_length + page_size - 1) / page_size;



    if (num_pages == 0) {

         return;
    }

    std::vector<unsigned char> vec(num_pages);


    // 注意：mincore 的第二个参数 size_t length 是指从 aligned_addr 开始的 *字节数*
    // 需要确保这个长度至少覆盖 num_pages * page_size？ 不，文档说的是字节长度。
    // 这里使用 total_length 是正确的，因为它代表了从 aligned_addr 开始需要检查的字节范围。
    int ret = mincore(aligned_addr, total_length, vec.data());

    // 检查 mincore 的返回值和 errno
    if (ret == -1) {
        // EFAULT: vec 指向无效地址 (不太可能用 std::vector)
        // EINVAL: addr 未按页面大小对齐 (我们已经处理了), 或 length 为负数 (size_t 不可能)
        // ENOMEM: 无法分配内核内部结构，或者 addr/length 指定的范围包含了未映射的内存区域
        // EAGAIN: 某些请求的页面暂时不可用 (如正在 I/O) - 这不一定是致命错误

         if (errno == ENOMEM) {
    
              // 在这种情况下，你可能需要采取特定的错误处理逻辑
               asmcode_exit(1); // 例如，认为这是异常情况并退出
         } else if (errno != EAGAIN) {
              // 对于非 EAGAIN 的其他错误，也可能需要退出
               asmcode_exit(1);
         }
         // 如果是 EAGAIN，可以根据需要决定是否重试或继续（vec中部分信息可能有效）
         // 为简单起见，这里在所有错误情况下都返回
         return;
    }

   

    bool found_non_resident = false;
    for (size_t i = 0; i < num_pages; ++i) {
        if (vec[i] & 0x01) {
            // 页面在 RAM 中
           
        } else {
            // 页面不在 RAM 中
           
            found_non_resident = true;
            // 你可以在这里添加特定的逻辑，如果页面不在内存中是预期之外的情况
            asmcode_exit(1);
        }
    }

    if (!found_non_resident) {
         
    }
}


// 循环校验crc
void SecuritySDK::Anti_Memory_Mincore_SafeText() {
    bool text_crc_initialized = false;
    uint32_t stored_text_crc = 0;

    while (true) {
        // 1. 获取当前 .text 段的内存范围
        auto text_section = get_text_section();
        //printf("[Debug] Current text_section: [%lx ~ %lx]\n", text_section.first, text_section.second);
        if (text_section.first == 0 || text_section.second == 0 || text_section.first >= text_section.second) {
            //fprintf(stderr, "[Error] Failed to get valid .text section range.\n");
            asmcode_exit(3);  // 出错时退出程序
            return;
        }

        // 2. 计算当前的 CRC
        size_t text_len = text_section.second - text_section.first;
        uint32_t current_crc = crc32(reinterpret_cast<void*>(text_section.first), text_len);
        //printf("[Debug] Calculated current CRC: %08x\n", current_crc);

        // 3. 检查 CRC 是否匹配
        if (!text_crc_initialized) {
            // 如果是第一次运行，初始化 CRC 值
            stored_text_crc = current_crc;
            text_crc_initialized = true;
            //printf("[Info] Initialized text section baseline CRC: %08x\n", stored_text_crc);
        } else {
            // 后续检查：比较当前的 CRC 和存储的基准 CRC
            if (current_crc == stored_text_crc) {
                // CRC 匹配，说明 .text 段没有被篡改
                //printf("[Info] Text section CRC check passed (%08x).\n", current_crc);
            } else {
                // CRC 不匹配，说明 .text 段可能被篡改
                //fprintf(stderr, "[ALERT] Text section CRC mismatch! Expected: %08x, Got: %08x\n", stored_text_crc, current_crc);
                //fprintf(stderr, "[ALERT] Potential tampering detected (e.g., debugger breakpoint). Exiting.\n");
                asmcode_exit(2);  // 出错时退出程序
                return;
            }
        }

        // 4. 每隔一段时间执行一次完整性检查
        std::this_thread::sleep_for(std::chrono::seconds(30));  // 每秒检查一次
    }
}




//检测是否存在于 虚拟沙箱的环境下的有关代码
// AntiVA 对外开放函数 用户通过调用该函数检查是否位于沙箱环境下 如果是就直接退出
// Check_Process_InRoot 检测进程是否在root用户下运行
// Get_Friendly_Process 检测进程是否有读取到的其他进程数量


/**
 * @brief 检查当前进程是否运行在 ROOT 用户状态下
 *
 * 该函数检查当前进程是否以 ROOT 用户身份运行。如果是，返回 1；如果不是，返回 -1；如果调用失败或发生其他错误，返回 0。
 *
 * @return int 如果进程以 ROOT 身份运行，返回 1；如果不是 ROOT 身份，返回 -1；调用失败或其他错误时返回 0。
 */
int Check_Process_InRoot() {
    // 获取当前用户 ID
    uid_t uid = getuid();

    // 检查用户是否是 ROOT
    if (uid == 0) {
        return 1; // 以 ROOT 用户身份运行
    }

    // 如果不是 ROOT
    if (uid != 0) { // This condition is redundant after the first check
        return -1; // 非 ROOT 用户
    }

    // Other errors or call failures - getuid() itself doesn't typically fail this way.
    // This return 0 path might be unreachable or represent a logic error.
    // A more robust check might involve geteuid() as well.
    return 0; // Placeholder for potential future error conditions
}


/**
 * @brief 获取系统中所有进程的 PID
 *
 * 该函数类似于 `ps` 命令，获取系统中所有进程的 PID，并返回获取到的进程数量。
 * 如果进程数量小于 2，返回 -1；否则返回进程数量；如果调用失败，返回 0。
 *
 * @return int 如果进程数量小于 2，返回 -1；否则返回进程数量；调用失败时返回 0。
 */
int Get_Friendly_Process() {
    DIR *dir;
    struct dirent *entry;
    int process_count = 0;

    // 打开 /proc 目录
    dir = opendir("/proc");
    if (dir == NULL) {
        perror("opendir");
        return 0; // 调用失败
    }

    // 遍历 /proc 目录
    while ((entry = readdir(dir)) != NULL) {
        // 检查目录名是否为数字（即进程 ID）
        // isdigit check is safer than just atoi > 0
        bool is_digit = true;
        for (int i = 0; entry->d_name[i] != '\0'; ++i) {
            if (!isdigit(entry->d_name[i])) {
                is_digit = false;
                break;
            }
        }
        if (entry->d_type == DT_DIR && is_digit && atoi(entry->d_name) > 0) {
            process_count++;
        }
    }

    // 关闭目录
    closedir(dir);

    // 检查进程数量
    if (process_count < 2) { // A real system should have more than 1 process (init)
        return -1; // 进程数量小于 2 - Suspicious
    }

    return process_count; // 返回进程数量
}



/**
 * @brief 检测并阻止进程在虚拟沙箱环境中运行
 *
 * 该函数执行以下检查以确保当前环境不是虚拟沙箱：
 * 1. 检查当前进程是否以ROOT用户权限运行。如果不是或检测失败，立即终止进程。
 * 2. 检查系统进程数量是否大于10个。如果进程数不足或检测失败，立即终止进程。
 *
 * 退出策略采用三重保障机制：
 * - 使用汇编级直接退出（绕过部分hook）
 * - 发送SIGKILL信号终止进程
 * - 调用标准库退出函数
 *
 * @note 任意检查不通过都会触发进程终止，终止操作具有攻击性且不可逆
 */
void AntiVA() {
    // 权限验证：必须运行在ROOT环境下 - This check might be problematic
    // Normal Android apps do NOT run as ROOT. Checking for ROOT might be a sign of
    // anti-anti-debugging trying to run the app in a privileged environment.
    // Re-evaluate if ROOT is the correct state to check for anti-VA.
    // A standard app should run as a non-root user. Checking if UID != 0 might be more appropriate for non-VA.
    if (Check_Process_InRoot() != 1) { // Check_Process_InRoot() returns 1 for ROOT
        goto exit_process; // This logic seems reversed for a standard app.
                           // If it's supposed to run as non-root, this check should be != -1.
    }

    // 环境验证：系统进程数需大于10个
    if (Get_Friendly_Process() <= 10) { // Number 10 is an arbitrary heuristic
        goto exit_process;
    }

    return;  // 运行到此处表示所有检查通过，直接返回

exit_process:
    asmcode_exit(0);         // 汇编层直接调用退出系统调用
    kill(getpid(), SIGKILL); // 发送自杀信号（内核级终止）
    exit(0);                 // 标准库退出（冗余保障）
}




//检测是否存在于 安卓VM 的环境下的有关代码
// AntiVM 对外开放函数 用户通过调用该函数检查是否位于VM 如光速虚拟机 下 如果是就直接退出
// Try_MaChaChong 尝试对本地444端口进行一次tcp收发来检查是否真的是root用户
// Scan_VMfile 检测是否有敏感文件存在

int Try_MaChaChong() {
    int sockfd;
    struct sockaddr_in servaddr;
    const int port = 444;
    const char *ip = "127.0.0.1";
    // Using UDP for Try_MaChaChong - The original code creates a DGRAM socket
    const char msg[] = {0x01, 0xFF};
    char buffer[2];

    // Create UDP socket (SOCK_DGRAM)
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        // perror("Socket creation failed"); // Commented out to avoid leaking info
        return -1;
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(port);
    // servaddr.sin_addr.s_addr = inet_addr(ip); // inet_addr is deprecated, use inet_pton
    if (inet_pton(AF_INET, ip, &servaddr.sin_addr) <= 0) {
        // perror("Invalid address/ Address not supported"); // Commented out
        close(sockfd);
        return -1;
    }

    // Binding a UDP socket to a specific IP/Port is usually done if it's a server.
    // For a client sending to a specific destination, bind is not strictly necessary
    // unless you need to bind to a specific local address/port.
    // The original code binds, which might be intended to check if binding to a
    // low port (444) is possible, implying root privileges. However, binding a
    // client socket to a fixed local port is unusual and might cause issues
    // if that port is already in use. Let's keep the original logic for now
    // but note this potential issue.

    // Attempt to bind socket to local address and port 444.
    // This might require root privileges depending on the system configuration.
    struct sockaddr_in localaddr;
    memset(&localaddr, 0, sizeof(localaddr));
    localaddr.sin_family = AF_INET;
    localaddr.sin_addr.s_addr = htonl(INADDR_ANY); // Bind to any local interface
    localaddr.sin_port = htons(port); // Attempt to bind to port 444

    if (bind(sockfd, (const struct sockaddr *)&localaddr, sizeof(localaddr)) < 0) {
        // perror("Bind failed"); // Commented out to avoid leaking info
        close(sockfd);
        return -1; // Binding to port 444 likely failed if not root
    }


    // Send message to the target IP and port
    // For UDP sendto, the destination address is needed here
    if (sendto(sockfd, msg, sizeof(msg), 0, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        // perror("Send failed"); // Commented out
        close(sockfd);
        return -1;
    }

    struct sockaddr_in cliaddr; // To store the source address of the incoming packet
    socklen_t len = sizeof(cliaddr);
    fd_set readfds;
    struct timeval timeout;

    // Set timeout
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;

    FD_ZERO(&readfds);
    FD_SET(sockfd, &readfds);

    // Wait for message reception or timeout
    int activity = select(sockfd + 1, &readfds, NULL, NULL, &timeout);

    if (activity < 0) {
        // perror("Select error"); // Commented out
        close(sockfd);
        return -1;
    } else if (activity == 0) {
        // Timeout occurred - No response received
        // fprintf(stderr, "Timeout occurred\n"); // Commented out
        close(sockfd);
        return 0; // No response might indicate no service or not a root environment responding
    } else {
        // Data is available to be read
        // Use recvfrom to read from the UDP socket and get the source address
        if (recvfrom(sockfd, buffer, sizeof(buffer), 0, (struct sockaddr *)&cliaddr, &len) < 0) {
            // perror("Receive failed"); // Commented out
            close(sockfd);
            return -1;
        }

        // Compare received message with the sent message
        if (memcmp(buffer, msg, sizeof(msg)) == 0) {
            // Received message matches the sent message
            close(sockfd);
            return 1; // Success: received expected response
        } else {
             // Received data, but it doesn't match the expected response
             close(sockfd);
             return 0;
        }
    }

    // This line should ideally not be reached if all paths above close the socket and return
    // close(sockfd); // Redundant
    // return 0; // Redundant
}



/**
 * @brief 判断路径是否为有效的文件或文件夹
 *
 * @param path 需要判断的路径
 * @return 1 如果路径存在，-1 如果路径不存在，0 如果发生stat的其他错误
 */
int check_path(const char *path) {
    struct stat stat_buf;

    // Use stat to get path info
    if (stat(path, &stat_buf) == 0) {
        // If stat returns 0, the path exists
        return 1;
    }

    // If stat returns an error
    if (errno == ENOENT) {
        // Path does not exist
        return -1;
    }

    // Other errors occurred during stat
    // perror("stat failed"); // Commented out to avoid leaking info
    return 0; // Return 0 for other errors
}

/**
 * @brief 扫描虚拟机特征文件，检测当前环境是否为虚拟机。
 *
 * 该函数会遍历一系列预定义的虚拟机特征文件路径，使用 `check_path` 函数检查这些路径是否存在。
 * 如果找到任何一个存在的文件，则认为当前环境是虚拟机，函数将立即返回 1。
 * 如果所有文件都不存在且没有发生非 ENOENT 错误，则返回 0。
 * 如果在检查过程中发生了非 ENOENT 错误，则返回 -1。
 *
 * @return int 返回值表示扫描结果：
 * - 1: 检测到虚拟机特征文件，当前环境可能是虚拟机。
 * - 0: 未检测到虚拟机特征文件，当前环境可能不是虚拟机。
 * - -1: 在检查过程中发生了非 ENOENT 错误。
 */
int Scan_VMfile() {
    const char* path[] = {
        "/system/bin/androVM-prop",                                // 检测androidVM
        "/system/bin/microvirt-prop",                                // 检测逍遥模拟器--新版本找不到特征
        "/system/lib/libdroid4x.so",                                // 检测海马模拟器
        "/system/bin/windroyed",                                     // 检测文卓爷模拟器
        "/system/bin/nox-prop",                                    // 检测夜神模拟器--某些版本找不到特征
        "/system/lib/libnoxspeedup.so",                                // 检测夜神模拟器
        "/system/bin/ttVM-prop",                                     // 检测天天模拟器
        "/data/.bluestacks.prop",                                    // 检测bluestacks模拟器  51模拟器
        "/system/bin/duosconfig",                                    // 检测AMIDuOS模拟器
        "/system/etc/xxzs_prop.sh",                                // 检测星星模拟器
        "/system/etc/mumu-configs/device-prop-configs/mumu.config", // 网易MuMu模拟器
        "/system/priv-app/ldAppStore",                               // 雷电模拟器
        "/system/bin/ldinit",                                      // 雷电模拟器
        "/system/bin/ldmountsf",                                   // 雷电模拟器
        "/system/app/AntStore",                                    // 小蚁模拟器
        "/system/app/AntLauncher",                                 // 小蚁模拟器
        "/vmos.prop",                                                // vmos虚拟机
        "/fstab.titan",                                            // 光速虚拟机
        "/init.titan.rc",                                          // 光速虚拟机
        "/x8.prop",                                                // x8沙箱和51虚拟机
        "/system/lib/libc_malloc_debug_qemu.so",                   // AVD QEMU
        "/system/bin/microvirtd",
        "/dev/socket/qemud",
        "/dev/qemu_pipe"
    };

    int error_occurred = 0; // Flag to indicate if a non-ENOENT error occurred

    for (size_t i = 0; i < sizeof(path) / sizeof(path[0]); ++i) {

        // Use check_path function to check if the path exists
        int result = check_path(path[i]);
        if (result == 1) {
            return 1; // File exists, return immediately
        } else if (result == 0) {  // An error other than ENOENT occurred
             error_occurred = -1; // Indicate that an error occurred, but continue checking
             // Note: The original logic returned 0 on other errors.
             // Returning -1 immediately on the first other error might be better,
             // or return -1 only if no VM file is found and other errors did occur.
             // Let's follow the original intent of returning -1 if *any* non-ENOENT
             // error happened during the checks, provided no VM file was found first.
        }
        // if result is -1 (path does not exist), continue checking the next file
    }

    // After checking all paths:
    // If error_occurred is -1, it means some stat calls failed for reasons other than ENOENT.
    // Otherwise, if no VM file was found (result was always -1), return 0.
    return error_occurred == -1 ? -1 : 0;
}


/**
 * @brief 检测并阻止进程在虚拟沙箱环境中运行
 *
 * 该函数执行以下检查以确保当前环境不是虚拟沙箱：
 * 1. 尝试进行网络通信测试。如果测试失败，立即终止进程。
 * 2. 检查指定特征文件是否存在。如果存在，立即终止进程。
 *
 * 退出策略采用三重保障机制：
 * - 使用汇编级直接退出（绕过部分hook）
 * - 发送SIGKILL信号终止进程
 * - 调用标准库退出函数
 *
 * @note 任意检查不通过都会触发进程终止，终止操作具有攻击性且不可逆
 */
void AntiVM() {
    // 网络通信测试
    // This check relies on binding to port 444 and receiving a specific UDP packet.
    // This is a fragile check that depends heavily on the specific VM's network setup
    // and might have false positives/negatives or require root on a real device.
    if (Try_MaChaChong() != 1) {
        goto exit_process;
    }

    // 特征文件检查
    if (Scan_VMfile() == 1) {
        goto exit_process;
    }
     // If Scan_VMfile returns -1 (other errors), the original code continues.
     // We might want to reconsider exiting on such errors as they could indicate
     // file system tampering or an unusual environment. For now, following original logic.


    return;  // 运行到此处表示所有检查通过，直接返回

exit_process:
    asmcode_exit(0);         // 汇编层直接调用退出系统调用
    kill(getpid(), SIGKILL); // 发送自杀信号（内核级终止）
    exit(0);                 // 标准库退出（冗余保障）
}






/**
 * @brief 获取设备 wlan0 接口的 MAC 地址。
 *
 * 该函数尝试打开指定路径下的文件以读取 wlan0 接口的 MAC 地址。
 * 如果文件打开成功且读取到有效的 MAC 地址，则返回该地址；
 * 若文件打开失败或读取失败，则返回错误信息。
 *
 * @return char* 若成功获取 MAC 地址，返回指向该地址的指针；若失败，返回错误信息字符串 "ERROR"。
 * @note 返回的 MAC 地址字符串是动态分配的，调用者在使用完后需要使用 free() 释放内存，以避免内存泄漏。
 */

char* GET_wlan0_Mac() {
    // Open the file
    FILE *fp = fopen(MAC_ADDRESS_PATH, "r");
    if (fp == NULL) {
        // If open fails, return error message
        // perror("Failed to open MAC address file"); // Commented out to avoid leaking info
        return ERROR_MSG;
    }

    // Allocate space for MAC address
    // MAC address format like 'a2:65:1b:a4:68:77' needs 17 characters plus 1 null terminator
    char *mac_address = (char *)malloc(18 * sizeof(char));
    if (mac_address == NULL) {
        // perror("Failed to allocate memory for MAC address"); // Commented out
        fclose(fp);
        return ERROR_MSG;
    }

    if (fgets(mac_address, 18, fp) != NULL) {
        // Remove newline character (if present)
        mac_address[strcspn(mac_address, "\n")] = 0;
    } else {
        // If read fails, free allocated space and return error message
        // perror("Failed to read MAC address"); // Commented out
        free(mac_address);
        fclose(fp);
        return ERROR_MSG;
    }

    // Close the file
    fclose(fp);

    return mac_address;
}







// 创建线程的通用函数
int createThread(void* (*startRoutine)(void*), void* arg) {
    pthread_t threadId;
    // Use detached state if threads are not meant to be joined.
    // This avoids resource leaks if pthread_join is not called.
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    int result = pthread_create(&threadId, &attr, startRoutine, arg);

    pthread_attr_destroy(&attr); // Clean up attribute object

    if (result != 0) {
        // perror("Failed to create thread"); // Commented out to avoid leaking info
        return -1;
    }
    return 0;
}

// 防调试检测模块
void anti_ptrace() {
    // PTRACE_TRACEME is typically called early in the process lifecycle.
    // Calling it repeatedly in a thread might not have the desired effect
    // or could cause unexpected behavior if already being traced.
    // The standard anti-ptrace check is usually a single call near startup.
    // If it fails, it means a debugger is already attached.
    // Running this in a loop in a thread might be redundant or problematic.
    // Let's keep the original loop logic for now as requested by the user's code structure,
    // but note this is an unusual implementation pattern for anti-ptrace.
    while (1) {
        if (ptrace(PTRACE_TRACEME, 0, 0, 0) == -1) {
             // If ptrace(PTRACE_TRACEME) fails, it means we are being traced.
             // kill(getpid(), SIGKILL); // Immediate termination
             asmcode_exit(0); // Use the custom exit mechanism
        }
        p[0]++; // Increment counter for this module
        sleep(1); // Sleep to avoid busy-looping
    }
}

// 检测 TracerPid 的模块
void check_tracerpid() {
    while (1) {
        FILE* status = fopen("/proc/self/status", "r");
        if (status) {
            char line[256];
            while (fgets(line, sizeof(line), status)) {
                if (strstr(line, "TracerPid")) {
                    int tracerpid;
                    // Using sscanf carefully to avoid potential issues
                    if (sscanf(line, "TracerPid:\t%d", &tracerpid) == 1 && tracerpid != 0) {
                         // If TracerPid is non-zero, a debugger is attached.
                         // kill(getpid(), SIGKILL); // Immediate termination
                         asmcode_exit(0); // Use the custom exit mechanism
                    }
                    break; // Found TracerPid line, no need to read further
                }
            }
            fclose(status);
        } else {
             // Failed to open /proc/self/status - Suspicious environment?
             // Decide on error handling: exit or log and continue?
             // For anti-debugging, failing to read status might be a sign of tampering.
             // asmcode_exit(0); // Exit if status file can't be read
        }
        p[1]++; // Increment counter for this module
        sleep(1); // Sleep to avoid busy-looping
    }
}

// 检测特定端口活动的模块
void anti_serverport() {
    while (1) {
        // Checking /proc/net/tcp is a common technique, but the specific port (5D8A -> 23946)
        // needs context. Is 23946 a known port used by debugging tools or specific VMs?
        FILE* fd = fopen("/proc/net/tcp", "r");
        if (fd) {
            char line[512];
            // Skip the header line
            fgets(line, sizeof(line), fd);
            while (fgets(line, sizeof(line), fd)) {
                 // Check for the local address and port
                if (strstr(line, ":5D8A ")) { // Look for the local port 5D8A (23946) followed by a space
                    // Found a connection or listener on port 23946
                    // kill(getpid(), SIGKILL); // Immediate termination
                    asmcode_exit(0); // Use the custom exit mechanism
                }
            }
            fclose(fd);
        } else {
            // Failed to open /proc/net/tcp - Suspicious environment?
            // asmcode_exit(0); // Exit if tcp file can't be read
        }
        p[2]++; // Increment counter for this module
        sleep(1); // Sleep to avoid busy-looping
    }
}

// 检测进程状态的模块 - This appears to be a duplicate of check_tracerpid
void anti_processstatus() {
    // This function is functionally identical to check_tracerpid().
    // It checks for TracerPid in /proc/self/status.
    // It should likely be removed or replaced with a different process status check.
    while (1) {
        FILE* fd = fopen("/proc/self/status", "r");
        if (fd) {
            char line[256];
            while (fgets(line, sizeof(line), fd)) {
                if (strstr(line, "TracerPid")) {
                    int tracerpid;
                    if (sscanf(line, "TracerPid:\t%d", &tracerpid) == 1 && tracerpid != 0) {
                        // kill(getpid(), SIGKILL); // Immediate termination
                        asmcode_exit(0); // Use the custom exit mechanism
                    }
                    break;
                }
            }
            fclose(fd);
        } else {
             // Failed to open /proc/self/status
             // asmcode_exit(0); // Exit if status file can't be read
        }
        p[3]++; // Increment counter for this module
        sleep(1); // Sleep to avoid busy-looping
    }
}

// 防时间差调试模块
void anti_debug07() {
    while(1) { // Added while(1) loop to match other anti-debugging threads
        struct timeval t1, t2;
        gettimeofday(&t1, NULL);
        // Introduce a small, predictable delay here if measuring code execution time differences
        // Otherwise, the check t2.tv_sec - t1.tv_sec > 1 will almost always be false
        // unless the thread is scheduled very unfavorably.
        // A more typical time-based anti-debugging measures the time taken by a known operation
        // and compares it to an expected duration.
        // This current implementation seems flawed for detecting realistic time differences introduced by debuggers.
        // Let's assume the intent was to put some work between gettimeofday calls.
        // For the build fix, keeping the original structure.
        // For actual anti-debugging, this logic needs review.

        // Adding a small sleep or some dummy work here might be intended
        usleep(100); // Sleep for 100 microseconds as a placeholder for some work/delay

        gettimeofday(&t2, NULL);

        // The check `t2.tv_sec - t1.tv_sec > 1` is likely too coarse for typical debugging delays.
        // Debuggers usually introduce delays in the order of milliseconds or tens of milliseconds,
        // not whole seconds.
        // A more sensitive check would compare the difference in microseconds or milliseconds.
        long long diff_us = (t2.tv_sec - t1.tv_sec) * 1000000LL + (t2.tv_usec - t1.tv_usec);
        if (diff_us > 100000) { // Example: Check if time difference is more than 100ms
            // kill(getpid(), SIGKILL); // Immediate termination
            asmcode_exit(0); // Use the custom exit mechanism
        }

        p[4]++; // Increment counter for this module
        sleep(1); // Sleep to avoid busy-looping the check too frequently
    }
}


/**
 * @brief 检查当前可执行文件是否被魔改的UPX（XsafeShell）保护
 * 
 * 该函数通过以下步骤工作：
 * 1. 获取当前进程的可执行文件路径（通过 /proc/self/exe）。
 * 2. 使用内存映射(mmap)高效地将该文件加载到内存中。
 * 3. 在映射的内存中搜索预定义的关键字 "SafeShell"。
 *    关键字使用 std::string 进行存储，以利用OLLVM等混淆工具对C++字符串的保护。
 * 
 * 作为一个“闭包”函数，它自包含所有逻辑，不依赖外部状态，仅为返回一个验证结果。
 * 如果关键字不存在，可能意味着壳已被脱掉或程序被篡改。
 *
 * @return int 
 * @retval 1 如果找到了 "SafeShell" 关键字，表示程序受UPX保护，状态正常。
 * @retval 0 如果未找到关键字或在执行过程中发生任何错误，表示状态非正常。
 */
[[clang::annotate("+indgv +icall +indbr +fla +split +sub +antidebug +cfe +cie ^icall=3 ^indbr=3 ^indgv=3 ^split=3 ^sub=3 ^cfe=3 ^cie=3")]]
int GetIsUpx_inXsafeshell() {
    // 步骤 1: 使用 std::string 定义关键字，以配合OLLVM进行字符串混淆
    const std::string keyword_str = std::string(ULTIMATE_OBFUSCATE("SafeShell"));
    const size_t keyword_len = keyword_str.length();

    // 如果（由于某种原因）关键字为空，则逻辑无意义，直接返回失败
    if (keyword_len == 0) {
        return 0;
    }

    char exe_path[PATH_MAX];
    void* mapped_memory = MAP_FAILED;
    int fd = -1;
    struct stat st;
    int result = 0; // 默认返回值为0 (非正常)

    // 步骤 2: 获取当前可执行文件的路径
    ssize_t len = readlink("/proc/self/exe", exe_path, sizeof(exe_path) - 1);
    if (len == -1) {
        // 读取符号链接失败，直接返回非正常状态
        return 0;
    }
    exe_path[len] = '\0'; // readlink不保证空字符结尾，手动添加

    // 步骤 3: 打开文件并获取文件大小
    fd = open(exe_path, O_RDONLY);
    if (fd == -1) {
        // 文件打开失败
        return 0;
    }

    if (fstat(fd, &st) == -1) {
        // 获取文件状态失败
        close(fd);
        return 0;
    }
    const size_t file_size = st.st_size;

    // 如果文件大小小于关键字长度，则不可能包含该关键字
    if (file_size < keyword_len) {
        close(fd);
        return 0;
    }
    
    // 步骤 4: 将文件映射到内存
    mapped_memory = mmap(nullptr, file_size, PROT_READ, MAP_PRIVATE, fd, 0);
    // mmap之后，文件描述符就可以立即关闭，映射关系依然有效
    close(fd);

    if (mapped_memory == MAP_FAILED) {
        // 内存映射失败
        return 0;
    }

    // 步骤 5: 在映射的内存中搜索关键字
    // 使用 .c_str() 从 std::string 获取C风格的指针，传递给 memmem
    if (memmem(mapped_memory, file_size, keyword_str.c_str(), keyword_len) != nullptr) {
        // 找到了关键字，设置返回值为1 (正常)
        result = 1;
    }

    // 步骤 6: 解除内存映射并返回结果
    munmap(mapped_memory, file_size);

    return result;
}







//================================[START]==============================[END]
// 启动安全监控系统
int start_safe() {


    // Pass NULL for arg if the thread function doesn't need arguments
    if (createThread(reinterpret_cast<void* (*)(void*)>(anti_ptrace), NULL) != 0) return -1;
    if (createThread(reinterpret_cast<void* (*)(void*)>(check_tracerpid), NULL) != 0) return -1;
    if (createThread(reinterpret_cast<void* (*)(void*)>(anti_serverport), NULL) != 0) return -1;
    // The anti_processstatus function is a duplicate of check_tracerpid.
    // Consider removing one or changing anti_processstatus to do something different.
    if (createThread(reinterpret_cast<void* (*)(void*)>(anti_processstatus), NULL) != 0) return -1;
    if (createThread(reinterpret_cast<void* (*)(void*)>(anti_debug07), NULL) != 0) return -1;

    

    return 0;
}

// 安全替换函数
int safeReplace(int input) {
    if (input < 0 || input >= NUM_MODULES) {
        return -1; // Invalid input index
    }

    // Note: This function seems designed to *re-create* threads based on input.
    // If the threads are already running, creating them again might lead to issues
    // (e.g., resource leaks if not detached, multiple threads running the same checks).
    // It might be intended for dynamic starting of *specific* modules if they weren't started by start_safe,
    // or as a way to restart a module if it somehow stopped.
    // The current implementation creates a new thread every time safeReplace is called.
    // This might not be the desired behavior.

    int result = -1; // Default to failure
    switch (input) {
        case 0:
            result = createThread(reinterpret_cast<void* (*)(void*)>(anti_ptrace), NULL);
            break;
        case 1:
            result = createThread(reinterpret_cast<void* (*)(void*)>(check_tracerpid), NULL);
            break;
        case 2:
            result = createThread(reinterpret_cast<void* (*)(void*)>(anti_serverport), NULL);
            break;
        case 3:
            // Duplicate of case 1 (check_tracerpid)
            result = createThread(reinterpret_cast<void* (*)(void*)>(anti_processstatus), NULL);
            break;
        case 4:
            result = createThread(reinterpret_cast<void* (*)(void*)>(anti_debug07), NULL);
            break;
        default:
             // This case should not be reached due to the initial check
             return -1;
    }
     return result; // Return the result of createThread
}

// 检查安全系统是否正常工作
// This function checks if the counters p[i] have been incremented.
// It doesn't guarantee the threads are *still* running or working correctly,
// only that they were running long enough to increment the counter at least once.
int checkMatx() {
    for (int i = 0; i < NUM_MODULES; ++i) {
        if (p[i] == 0) {
            return -1; // Found a module that hasn't reported activity
        }
    }
    return 0; // All modules have reported activity at least once
}


#pragma clang optimize on