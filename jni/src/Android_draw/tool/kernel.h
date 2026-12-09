#ifndef __KERNEL_H__
#define __KERNEL_H__
#pragma once

// ================= C++ 标准库 =================
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <ctime>
#include <string>
#include <iostream>
#include <fstream>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
// ================= POSIX / Android =================
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/prctl.h>

struct maps_entry {
    uint64_t    vm_start;
    uint64_t    vm_end;
    uint8_t     perm_read;
    uint8_t     perm_write;
    uint8_t     perm_exec;
    uint8_t     perm_shared;
    char        path[256];
} __attribute__((packed));

struct maps_header {
    int32_t     pid;
    int32_t     count;
    uint32_t    entry_size;
    uint64_t    total_size;
} __attribute__((packed));

// ================= 网络 =================
#include <netinet/in.h>
#include <arpa/inet.h>
#include <linux/netlink.h>

// ================= 其他 =================
#include <ctype.h>

// ================= 项目内头 =================
#include "twtKernel.h"
#include "kernel_kpm_ko.h"
#include "paradise_api.h"
#include "LQ_api.h"
#include "time_driver.h"
#include "../DriverConfig.h"
//#include "ReadFunc.h"
#include <iostream>
#include <vector>
#include <initializer_list>
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>  // uintptr_t
#include <stddef.h>   // size_t
#include <unistd.h>   // pid_t
#include <pthread.h>  // pthread_mutex_t

#define MAX_PAYLOAD 1048

// 驱动接口类，支持内核版本4.9~6.12
class Driver
{
  public:
    // 类ID，记录类起始地址，用于判断初始化是否成功，防止空指针异常/段错误，gid != 0 则表示初始化成功
	uint64_t gid;
	
	// 类ID,记录类结束地址,作用同上
	uint64_t uid;
	
    // 构造方法
	Driver() : gid(0), uid(0)
	{
		// 由于开发阶段需要可变字符，若编译出现报错，使用 -w 参数即可
		initkey("4bf4e4bf11ae0cd5a65111c2808a8e93886f2eab616e21fa0c607afd2e07f730636c321a1c");
	}
	
    // 构析方法
    ~Driver();
            
	// 版本ID(密钥)，防止版本接口不一致导致内核崩溃，切勿随意更换，不需要手动调用
	void initkey(char *key);		    		
	
	// CPU亲和设置，cpuset(4)代表运行在CPU4上，cpuset(4,6)代表指定范围随机运行在CPU4-CPU6
	static void cpuset(uint8_t start, uint8_t end = 0);
    
    // 初始化pid并且同步帧率，默认90帧，最高支持240帧，创建一个读写对象务必要初始一次
	void initpid(pid_t pid, uint8_t fps = 90);	
	
	// 获取进程pid，传入进程(包名)，从内核层安全获取pid，当遇到加密混淆进程时可传入comm字段，参考/proc/pid/comm
	pid_t get_pid(const char *name, const char *comm = nullptr);
			
	// 获取模块地址，传入pid、接收指针、模块名、模块(长度)大小，当size=0时默认取模块第一行，从内核层安全获取模块地址，支持多线程
	bool get_module_base(pid_t pid, void *buffer, const char *name, size_t size = 0);
	
	// 获取地址内存段，传入pid、接收指针(接收16字节)、目标地址、内存段权限、模块名、是否模糊(当前内存段不匹配则尽可能返回下一段匹配的内存段)，从内核层安全获取内存段，支持多线程
	bool get_module_base(pid_t pid, void *buffer, uintptr_t addr, const char *prot, const char *name, bool fuzzy);
	
	// 硬件级读取数据，直接读硬件地址(直接内存访问)，传入目标地址、类型大小，指数级安全，由于不使用CPU，效率相应降低，该方法一般用于访问常驻、大块的内存，正确使用则效率最高，支持单进程多线程，支持 >= 5.4.x
	void *read_safe(uintptr_t addr, size_t size);
	
	// 无CPU缓存的第三方自建缓存内核读取写法，传入地址、接收指针、类型大小，不使用CPU缓存，使用第三方缓存，效率中等，支持单进程多线程，支持 >= 5.4.x
	bool read_nocache(uintptr_t addr, void *buffer, size_t size);

    // 内核层读取数据，使用记录法，读前记录CPU缓存，读后恢复读前CPU缓存状态，只读已映射到内核空间的地址，传入地址、接收指针、类型大小，支持单进程多线程，效率较高, 支持 >= 4.9.x
	bool read(uintptr_t addr, void *buffer, size_t size);
	
	// 内核层修改数据，只写已映射到内核空间的地址，传入地址、数据指针、类型大小，支持多线程
	bool write(uintptr_t addr, void *buffer, size_t size);

	// 模板方法，传入地址，返回地址上的值，支持多线程，该方法仅适用于8字节以下的基本类型
	template <typename T> T read_safe(uintptr_t addr)
	{
		// 使用简洁的c风格强转
		return *(T*)this->read_safe(addr, sizeof(T));
	}		
	
	// 模板方法，传入地址，返回地址上的值，支持多线程
	template <typename T> T read_nocache(uintptr_t addr)
	{
		T res{};
		if (this->read_nocache(addr, &res, sizeof(T)))
			return res;
		return 0;
	}
		
	// 模板方法，传入地址，返回地址上的(数据)值，支持多线程
	template <typename T> T read(uintptr_t addr)
	{
		T res{};
		if (this->read(addr, &res, sizeof(T)))
			return res;
		return 0;
	}
	
	// 模板方法，传入地址，修改后的(数据)值，支持多线程
	template <typename T> bool write(uintptr_t addr, T value)
	{
		return this->write(addr, &value, sizeof(T));
	}
	
	// 获取模块方法的封装 传入pid、模块名称，返回模块起始地址
	uintptr_t get_module_base(pid_t pid, char *name)
	{
	    struct
	    {
	        uintptr_t start;
	        uintptr_t end;
	    } addr{};
	    get_module_base(pid, &addr, name);
	    return addr.start;
	}
	
	// 获取模块方法的封装 传入pid、模块名称、模块长度，返回模块起始地址
	uintptr_t get_module_base(pid_t pid, char *name, size_t size)
	{
	    struct
	    {
	        uintptr_t start;
	        uintptr_t end;
	    } addr{};
	    get_module_base(pid, &addr, name, size);
	    return addr.start;
	}
	    
	// 解锁并释放资源 同一时间只能有一个用户在操作驱动(单进程多线程，最大支持 nproc/2 个线程) 进程结束后delete或者主动调用destroy释放资源，释放驱动,否则下次运行可能失败
	void destroy();
	
	// read 读取的最大字节长度 16384字节 具体看设备情况
	size_t read_max_size;
	
	// read_nocache 读取的最大长度 3072字节
    size_t read_nocache_max_size;
    
    // read_safe 读取的最大长度 4096
    size_t read_safe_max_size;
	/*
	    触摸事件有三个动作，按下、滑动、抬起
	    1.滑动事件：从A点滑动到B点，途径C点，则需要三个坐标，(Xa,Ya) (Xc,Yc) (Xb,Yb) 需要完成三个动作+延时：A点按下→A点滑动→延时→C点滑动→延时→B点滑动→B点抬起
	    2.单击事件：单击A点，则需要一个坐标，(Xa,Ya) 需要完成两个动作：A点按下→延时→A点抬起
		
	    该方法为触摸事件初始化，要使用触摸事件必须要进行初始化，参数为分辨率宽和高，如1080x2340,即传入1080,2340
	    以对象为最小单位，一个进程/线程可以使用一个或多个对象，但不能一个对象用于多线程。
	*/
	bool uinput_init(uint16_t width, uint16_t height);
	
	/*
	    传入屏幕坐标(x，y)，仅用于滑动事件，且最后一次调用后必须调用uinput_up进行抬起释放触摸点，否则将会出现卡屏/接触不良/无反应等等效果(参考你三根手指按在屏幕上，第四根滑后台，结果无法滑出)，若分辨率为1080x2340，竖屏下需要满足 0 < x && x < 1080, 0 < y && y < 2340 ，横屏下需要满足 0 < y && y < 1080, 0 < x && x < 2340
	    自带随机坐标、模拟真实手指(至少有一根手指在屏幕上，触摸事件才能生效)、反检测等等功能
	*/
	void uinput_move(int x, int y);
	
	// 传入屏幕坐标(x，y)，用于单击事件和滑动事件，特性同上
	void uinput_down(int x, int y);
	
	// 抬起并释放触摸点，任何一个触摸事件完成后都需要调用该方法，若出现卡屏/接触不良/无反应，都是触摸事件完成后没有及时调用该方法，若真出现卡屏现象，则只需要关闭触摸屏(息屏)即能恢复
	void uinput_up();
	
	// 从静态随机池中获取随机坐标，传入屏幕坐标x或者y，默认熵值25, 返回一个随机x或者y，并且有效，相比于一般随机(rand() % x)函数，该方法使用静态池(百万级别)模拟自然随机数，具有高效+高随机
	int uinput_rand(int val);
	
	// 该方法将重置随机池，传入屏幕坐标x或者y，传入一个熵，熵越大越混乱，取值1 ~ 100，若每次传入的熵值不同，则重置随机池 ，返回一个随机x/y，一个循环中输入一个固定熵值即可，否则效率将无限降低
	int uinput_rand(int val, int rand);
};


//extern std::unique_ptr<Driver> kpm_driver;  // 声明全局变量 kpm_driver
inline std::unique_ptr<Driver> kpm_driver;
 
inline Driver* kma = nullptr;
//----------------------------------------------------分割线------------------------------------------------------------

//----------------------------------------------------橘子驱动------------------------------------
class OrangeKernel {
  public:
    OrangeKernel(char *Key);   // 初始化对接
    bool DockOrangeKernel(pid_t pid,bool IsKernelTouch);  // 正式对接,可以重复修改pid来实现管理不同进程的内存
 //  ~OrangeKernel() noexcept { Exit(); }    
/*   	~OrangeKernel()
	{		
        Exit();
        //在析构时自动调用
	}   */
	
	
    void Exit(void);
    

    void KTouch_Down(int slot,int x, int y);//手指编号，xy坐标
    void KTouch_Up(int slot);//手指编号

    bool Read(uintptr_t addr, void *buffer, size_t size);
    bool Write(uintptr_t addr, void *buffer, size_t size);

    uintptr_t Get_ModuleBase(char *name);
    uintptr_t Get_ModuleBaseBss(char *name);
    struct maps_header *GetAllMaps(pid_t pid);

    template <typename T> T read(uintptr_t addr);    

    template <typename T> void read_queue(uintptr_t addr,void *buffer,int offset1);    
    template <typename T> void read_queue(uintptr_t addr,void *buffer,int offset1,int offset2);    
    template <typename T> void read_queue(uintptr_t addr,void *buffer,int offset1,int offset2,int offset3);    
    template <typename T> void read_queue(uintptr_t addr,void *buffer,int offset1,int offset2,int offset3,int offset4);    
    template <typename T> void read_queue(uintptr_t addr,void *buffer,int offset1,int offset2,int offset3,int offset4,int offset5);
    void Read_Queue_Async();
        
    template <typename T> T read_queue_now(uintptr_t addr,int offset1);    
    template <typename T> T read_queue_now(uintptr_t addr,int offset1,int offset2);    
    template <typename T> T read_queue_now(uintptr_t addr,int offset1,int offset2,int offset3);    
    template <typename T> T read_queue_now(uintptr_t addr,int offset1,int offset2,int offset3,int offset4);    
    template <typename T> T read_queue_now(uintptr_t addr,int offset1,int offset2,int offset3,int offset4,int offset5);

  private:
    int Read_Queue(uintptr_t addr,int count, int offset[],void *buffer, size_t size);
    int Read_Queue_Now(uintptr_t addr,int count, int offset[],void *buffer, size_t size);  
    
};


//inline OrangeKernel* OrangeKernelTool = nullptr;
inline OrangeKernel* OrangeKernelTool;


#include "ReadFunc.h"
//---------------------------------------------------------------------------------------------------------------------

class LinYu_Kernel {

    private:
        int fd;
        pid_t pid;

    public:
        // 初始化对接
        LinYu_Kernel(char *Name, char *Key);
        ~LinYu_Kernel();
        // 初始化进程
        void initialize(pid_t target_pid);
        // 按进程名查 PID
        pid_t GetPid(const char *name);
        // 判断 PID 是否仍存活
        bool Is_Process_Alive(pid_t check_pid);
        // 获取模块基址
        uintptr_t Get_ModuleBase(char *name);
        // 获取模块 BSS段基址
        uintptr_t Get_ModuleBaseBss(char *name);
        // 获取线程 TPIDR_EL0 寄存器值
        uint64_t Get_TPIDR_EL0(pid_t target_tid = 0);

        /* 目标线程 GP / FPR 寄存器直读直写（绕过 ptrace） */
        struct GpRegs {
            uint64_t regs[31] = {};
            uint64_t sp = 0;
            uint64_t pc = 0;
            uint64_t pstate = 0;
        };
        bool GpRegs_Read(pid_t target_tid, GpRegs *out);
        bool GpRegs_Write(pid_t target_tid, const GpRegs *in);
        struct FprState {
            uint32_t reg_mask = 0;
            uint8_t vregs[32][16] = {};
            uint32_t fpsr = 0;
            uint32_t fpcr = 0;
        };
        bool Fpr_Read(pid_t target_tid, uint32_t reg_mask, FprState *out);
        bool Fpr_WriteFloats(pid_t target_tid, uint32_t count,
                             const uint32_t *reg_indices, const float *values);
        bool Fpr_Rmw(pid_t target_tid, uint32_t read_mask, uint32_t write_count,
                     const uint32_t *write_indices, const float *write_values,
                     FprState *out);

        // 内存读写
        bool read(uintptr_t addr, void *buffer, size_t size);
        bool read_safe(uintptr_t addr, void *buffer, size_t size);
        bool read_fast(uintptr_t addr, void *buffer, size_t size);
        bool read_ptem(uintptr_t addr, void *buffer, size_t size);
        bool read_line(uintptr_t addr, void *buffer, size_t size);
        bool write(uintptr_t addr, void *buffer, size_t size);
        
        template <typename T>
        T read(uintptr_t addr)
        {
            T res{};
            if (this->read(addr, &res, sizeof(T)))
                return res;
            return {};
        }

        template <typename T>
        T read_safe(uintptr_t addr)
        {
            T res{};
            if (this->read_safe(addr, &res, sizeof(T)))
                return res;
            return {};
        }

        template <typename T>
        T read_fast(uintptr_t addr)
        {
            T res{};
            if (this->read_fast(addr, &res, sizeof(T)))
                return res;
            return {};
        }

        template <typename T>
        T read_ptem(uintptr_t addr)
        {
            T res{};
            if (this->read_ptem(addr, &res, sizeof(T)))
                return res;
            return {};
        }

        template <typename T>
        T read_line(uintptr_t addr)
        {
            T res{};
            if (this->read_line(addr, &res, sizeof(T)))
                return res;
            return {};
        }

        template <typename T>
        bool write(uintptr_t addr, T value)
        {
            return this->write(addr, &value, sizeof(T));
        }
        
        // 切换触摸实现模式：0=fops合并 1=kprobe 2=直接注入 3=MT Slot(slot值范围 0–4) 4=MT-B注入
        bool Touch_SetMode(int mode);
        // 触摸事件：手指编号，xy坐标
        void Touch_Down(int slot, int x, int y);
        void Touch_Move(int slot, int x, int y);
        void Touch_Up(int slot);
        
        // 陀螺仪事件：x, y坐标 Update更新陀螺仪事件 Up停止陀螺仪事件
        void Gyro_Update(float x, float y);
        void Gyro_Up();

        // 隐藏功能：ps/ls/cat 等无法看到
        bool Hide_Path(const char* path, bool hide);       // 按路径隐藏文件/目录（全隐藏：ls+cd+open+read）
        bool Hide_Path_Normal(const char* path, bool hide);  // 仅 ls/cd 隐藏，open/read 不拦截
        bool Hide_Process(pid_t pid);                      // 按 PID 隐藏进程（进程退出时自动取消）
        bool Hide_GpuInfo(pid_t pid);                     // 隐藏 GPU 节点（务必创建节点前调用）

        /* 系统调用追踪（openat/close/read/write）
            struct linyu_syscall_event {
                pid_t pid;
                int syscall_nr;   // 56=openat 57=close 63=read 64=write
                long retval;
                uint64_t timestamp_ns;
                uint64_t duration_ns;
                unsigned long args[6];
            };
        */
        bool SyscallTrace_Start(pid_t target_pid);   // target_pid=0 追踪所有进程
        bool SyscallTrace_Stop(void);
        bool SyscallTrace_Clear(void);
        int SyscallTrace_List(void* events, size_t capacity);  // events 需 capacity*SyscallTrace_EventSize() 字节；每项布局: pid_t,int,long,uint64_t,uint64_t,unsigned long[6]；返回实际数量或 -1
        static size_t SyscallTrace_EventSize(void);

        /* 硬件断点：hwbp_type（1=R 2=W 3=RW 4=X），len=1~8，scope=0/1/2
            新结构支持最多 16 个断点地址；旧的 addr/type/len/scope 方式仍会自动填到 points[0]。
            struct LinYu_HwbpPoint {
                int bt;
                int bl;
                int bs;
                uint64_t hit_addr;
                int record_count;
                // 后面是该地址的寄存器记录数组
            };
            struct LinYu_HwbpInfo {
                uint64_t num_brps;
                uint64_t num_wrps;
                struct LinYu_HwbpPoint points[16];
            };
            struct LinYu_HwbpCtlCmd {
                pid_t pid;
                uint64_t addr;
                int type;
                int len;
                int scope;
                int status;
            };
        */
        bool Hwbp_Set(struct LinYu_HwbpCtlCmd *cmd);
        bool Hwbp_Remove(void);
        bool Hwbp_GetInfo(struct LinYu_HwbpInfo *out);

        /* 远程函数调用（基于异常信号注入）
            * 
            *   把 SIGSEGV 重定向调用机制下沉到内核——在目标进程（如 system_server）
            *   的目标线程中执行 fn(args[0]..args[7])。函数返回时通过 LR=0 触发
            *   SIGSEGV，由驱动 hook arm64_force_sig_fault 拦截：
            *     - 抓取 x0~x7 作为整型返回值
            *     - 抓取 v0~v7 作为 HFA 浮点返回值（FVector 这种 3 float HFA
            *       在 v0/v1/v2 的低 32 位）
            *     - sret_size>0 时还从栈上的 sret buffer 读出大结构体返回值
            *   随后恢复调用前 GP/FPSIMD 现场，使目标进程"无痕"完成一次外部调用。
            *
            * AAPCS64 返回值约定速查：
            *   ★ 整型/指针 (<=16 字节)         → x0/x1
            *   ★ HFA (<=4 个同类型 float/double) → v0~v3（FVector 走 v0/v1/v2）
            *   ★ 其他大结构体 (FTransform 等)   → 调用者在 X8 给一个 buffer 地址，
            *                                       被调用者写到 *X8（sret/indirect
            *                                       result）。要用 RemoteCallSret
            *                                       或 RemoteCallTransform。
            *
            * 注意事项：
            *   - 目标线程必须在用户态可被调度（不能阻塞在内核长 syscall 中）
            *   - 反射 thunk（exec*）签名是 (UObject*, FFrame&, void*)，**不能**
            *     当作普通 native 函数直接调，需要找紧跟其后的 native 实现。
        */

        struct FVector3 {float X, Y, Z;};
        /* 核心实现：所有 RemoteCall* 重载都基于此函数。
        *   x8_in       sret_size==0 时直接写入 X8 寄存器；sret_size>0 时被忽略
        *   sret_size   >0 表示驱动自动在目标线程栈上预留 buffer，X8=buffer，
        *               函数返回后把 buffer 内容拷贝到 ret_buf（最多 64 字节）
        *   ret_regs    可空：不需要 x0~x7 时传 nullptr
        *   ret_vregs   可空：不需要 v0~v7 时传 nullptr
        *   ret_buf     当 sret_size>0 时存放被调用者写入的内容（>= sret_size 字节） */
        bool RemoteCallEx(pid_t target_pid, pid_t target_tid,
                        uintptr_t fn,
                        const uint64_t args[8],
                        uint64_t x8_in,
                        uint32_t sret_size,
                        uint64_t ret_regs[8],
                        uint64_t ret_vregs[16],
                        void *ret_buf,
                        uint32_t timeout_ms = 1000);

        bool RemoteCall(pid_t target_pid, pid_t target_tid,
                        uintptr_t fn,
                        const uint64_t args[8],
                        uint64_t ret_regs[8],
                        uint64_t ret_vregs[16],
                        uint32_t timeout_ms = 1000);

        // 兼容重载：不取浮点返回值
        bool RemoteCall(pid_t target_pid, pid_t target_tid,
                        uintptr_t fn,
                        const uint64_t args[8],
                        uint64_t ret_regs[8],
                        uint32_t timeout_ms = 1000);

        // 便捷重载：传入参数列表（最多 8 个），返回 x0
        uint64_t RemoteCall(pid_t target_pid, uintptr_t fn,
                            uint64_t a0 = 0, uint64_t a1 = 0,
                            uint64_t a2 = 0, uint64_t a3 = 0,
                            uint64_t a4 = 0, uint64_t a5 = 0,
                            uint64_t a6 = 0, uint64_t a7 = 0);

        // 便捷重载：直接返回 FVector3（HFA 返回，比如返回 plain FVector 的函数）
        FVector3 RemoteCallFVector(pid_t target_pid, uintptr_t fn,
                                uint64_t a0 = 0, uint64_t a1 = 0,
                                uint64_t a2 = 0, uint64_t a3 = 0,
                                uint64_t a4 = 0, uint64_t a5 = 0,
                                uint64_t a6 = 0, uint64_t a7 = 0);

        /* 便捷封装：调用返回大结构体（sret/indirect result）的函数。
        *   sret_size  返回值总字节数（最大 64）
        *   out_buf    长度 >= sret_size 的输出缓冲区，函数返回后填入 *X8 内容
        *   a0~a7      入参；this 指针应放在 a0
        * 例：调用一个返回 48 字节 FTransform 的 native 函数：
        *   uint8_t tr[48];
        *   LinYu->RemoteCallSret(pid, fn, 48, tr, rootComp);
        *   // FVector translation = *(FVector*)(tr + 0x10);  */
        bool RemoteCallSret(pid_t target_pid, uintptr_t fn,
                            uint32_t sret_size, void *out_buf,
                            uint64_t a0 = 0, uint64_t a1 = 0,
                            uint64_t a2 = 0, uint64_t a3 = 0,
                            uint64_t a4 = 0, uint64_t a5 = 0,
                            uint64_t a6 = 0, uint64_t a7 = 0);

        /* 便捷封装：调用返回 UE4 FTransform 的函数（如 K2_GetComponentToWorld
        * 的 native 实现），从 sret buffer +0x10 处取出 Translation 作为 FVector3
        * 返回。
        *   this_ptr   传给 X0 的 this 指针（USceneComponent* 或 AActor*）
        * 注意：fn 必须是 native 实现入口，不是反射 thunk。 */
        FVector3 RemoteCallTransform(pid_t target_pid, uintptr_t fn,
                                    uint64_t this_ptr);

        /* ========================== 批量调用 API ==========================
        * N 次远程调用串成单次注入，整批耗时 ≈ 单次（~100us），不再随 N 线性增长。
        *
        * 用法：
        *   std::vector<LinYu_Kernel::RemoteCallEntry> ents(N);
        *   for (int i = 0; i < N; i++) {
        *       ents[i].fn        = fnAddr;
        *       ents[i].args[0]   = thisPtrs[i];
        *       ents[i].sret_size = 48;            // FTransform
        *   }
        *   LinYu->RemoteCallBatch(pid, 0, ents.data(), ents.size());
        *   for (int i = 0; i < N; i++) {
        *       FVector pos;
        *       memcpy(&pos, ents[i].ret_buf + 0x10, sizeof(pos));
        *   }
        *
        * 注意：
        *   - 第 i+1 次的 args **不能依赖**第 i 次的 ret_*（所有 fn 串行无回旋）；
        *     有依赖时拆成两次 RemoteCallBatch 提交。
        *   - 整批走的是同一个目标线程，期间该线程被持续占用直到末尾。 */
        static constexpr unsigned RemoteCallBatchMax = 256;
        struct RemoteCallEntry {
            uintptr_t fn        = 0;
            uint64_t  args[8]   = {0};
            uint64_t  x8        = 0;        /* sret_size==0 时直传 X8 */
            uint32_t  sret_size = 0;        /* >0 时驱动自动分配 buffer */
            /* outputs */
            uint64_t  ret_regs[8]  = {0};   /* x0~x7 */
            uint64_t  ret_vregs[16] = {0};  /* v0~v7 (HFA) */
            uint8_t   ret_buf[64]  = {0};   /* sret 内容 */
        };
        /* 批量执行：返回 true 表示完整成功；false 表示中途出错或超时，
        * out_done_count 给出已完成的调用数。
        *   target_tid==0 时使用 target_pid。
        *   timeout_ms==0 时驱动默认 5000ms（适合 N 较大时）。 */
        bool RemoteCallBatch(pid_t target_pid, pid_t target_tid,
                            RemoteCallEntry *entries, uint32_t count,
                            uint32_t timeout_ms = 0,
                            uint32_t *out_done_count = nullptr);

        /* 批量获取 FTransform.Translation：传入 N 个 this 指针，
        * 一次 IOCTL 拿回 N 个 FVector3。
        *   fn        FTransform sret 函数地址（如 K2_GetComponentToWorld native）
        *   this_ptrs 长度 count 的 this 指针数组（X0）
        *   out_pos   长度 count 的 FVector3 数组（输出）
        *   返回成功完成的调用数（== count 表示全部成功）。 */
        uint32_t RemoteCallTransformBatch(pid_t target_pid, uintptr_t fn,
                                      const uint64_t *this_ptrs,
                                      uint32_t count,
                                      FVector3 *out_pos,
                                      uint32_t timeout_ms = 0);
                          
};

inline twtDriver* twt_driver = nullptr; //twt驱动指针
 inline LinYu_Kernel* linyu_driver = nullptr;
inline paradise_driver* paradise_driver_tool = nullptr;
inline LQ_driver* lq_driver_tool = nullptr;
// Kairos/TimeDriver：接入内存读写、模块查询以及内核触摸 API。
inline TimeDriver* time_driver = nullptr;
//dit pro kpm
// ================= DitPro_KPM 适配器（来自 ditPro_kpm对接.cpp）=================



// 全局指针（跟你现有 kpm_driver / twt_driver 风格一致）
//inline DitProKpmDriver* ditpro_kpm_driver = nullptr;

inline bool IsDitProDriver(int value)
{
    return value == 12 || value == 15;
}

inline bool IsParadiseDriver(int value)
{
    return value == 16;
}

inline bool IsLQDriver(int value)
{
    return value == 17;
}

inline bool IsTimeDriver(int value)
{
    return value == 18 || value == 19;
}

// 在 draw.cpp 中按当前屏幕尺寸初始化 Kairos 内核触摸。
bool InitTimeDriverTouchOnce(bool force = false);



class Drivers
{
private:
    int sock_fd;
    struct sockaddr_nl dest_addr;
    struct nlmsghdr* nlh;
    struct iovec iov;
    struct msghdr msg;
    pid_t pid;
    int fd;

    // dit 3.3
    struct Memory_uct
    {
        int read_write; // 读或者写
        int pid;
        uintptr_t addr;
        void* buffer;
        size_t size;
    };

    // dit pro 3.3
    struct Ditpro_uct
    {
        int read_write; // 读或者写
        int pid;
        uintptr_t addr;
        void* buffer;
        size_t size;
        int wendi; // 这个是判断只进行属于我们的操作,616
    };

    // dit或者dit pro的读是0x400,写是0x200
    // gt或者qx读是0x801,0x802

    typedef struct _COPY_MEMORY
    {
        pid_t pid;
        uintptr_t addr;
        void* buffer;
        size_t size;
    } COPY_MEMORY;

    typedef struct _MODULE_BASE
    {
        pid_t pid;
        char* name;
        uintptr_t base;
    } MODULE_BASE_;

    // 一堆没用的东西
    enum OPERATIONS
    {   
        OP_INIT_KEY = 0x800,
        OP_READ_MEM = 0x801,
        OP_WRITE_MEM = 0x802,
        // OP_MODULE_BASE = 0x803,
        OP_HIDE_PROCESS = 0x804,
        OP_PID_HIDE_PROCESS = 0x805,
        OP_GET_PROCESS_PID = 0x806,
        HOOK_OP_READ_MEM = 601,
HOOK_OP_WRITE_MEM = 602,
HOOK_OP_MODULE_BASE = 603,
HOOK_OP_HIDE_PROCESS = 605, // 隐藏进程功能
    };

inline bool DetectHookDriver()  //hook驱动检测
{
    int test_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (test_fd < 0)
    {
        return false;
    }

    COPY_MEMORY test_cm;
    test_cm.pid = getpid();
    test_cm.addr = 0;
    test_cm.buffer = nullptr;
    test_cm.size = 0;

    errno = 0;
    int result = ioctl(test_fd, HOOK_OP_READ_MEM, &test_cm);
    int saved_errno = errno;

    close(test_fd);

    if (result == 0)
    {
        return true;
    }

    if (saved_errno != ENOTTY)
    {
        return true;
    }

    return false;
}
    char* proc_Sch()
    {
        struct dirent* de;
        DIR* dr = opendir("/proc");
        char* device_path = NULL;

        if (dr == NULL)
        {
            printf("Could not open /proc directory");
            return NULL;
        }

        while ((de = readdir(dr)) != NULL)
        {
            if (strlen(de->d_name) != 6 || strcmp(de->d_name, "NVISPI") == 0 || strcmp(de->d_name, "aputag") == 0 || strcmp(de->d_name, "asound") == 0 || strcmp(de->d_name, "clkdbg") == 0 || strcmp(de->d_name, "crypto") == 0 || strcmp(de->d_name, "driver") == 0 || strcmp(de->d_name, "mounts") == 0 || strcmp(de->d_name, "pidmap") == 0)
            {
                continue;
            }
            int is_valid = 1;
            for (int i = 0; i < 6; i++)
            {
                if (!isalnum(de->d_name[i]))
                {
                    is_valid = 0;
                    break;
                }
            }
            if (is_valid)
            {
                device_path = (char*)malloc(11 + strlen(de->d_name));
                sprintf(device_path, "/proc/%s", de->d_name);
                struct stat sb;
                if (stat(device_path, &sb) == 0 && S_ISREG(sb.st_mode))
                {
                    break;
                }
                else
                {
                    free(device_path);
                    device_path = NULL;
                }
            }
        }
        puts(device_path);
        closedir(dr);
        return device_path;
    }

    char* dev_Sch()
    {
        const char* dev_path = "/dev";
        DIR* dir = opendir(dev_path);
        if (dir == NULL)
        {
            printf("无法打开/dev目录\n");
            return NULL;
        }

        struct dirent* entry;
        char file_path[256];
        while ((entry = readdir(dir)) != NULL)
        {
            if (strstr(entry->d_name, "std") != NULL || strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0 || strstr(entry->d_name, "gpiochip") != NULL || strstr(entry->d_name, "common") != NULL || strstr(entry->d_name, "accdet") != NULL)
            {
                continue;
            }

            if (strchr(entry->d_name, '_') != NULL || strchr(entry->d_name, '-') != NULL || strchr(entry->d_name, ':') != NULL)
            {
                continue;
            }

            sprintf(file_path, "%s/%s", dev_path, entry->d_name);

            struct stat file_info;
            if (stat(file_path, &file_info) < 0)
                continue;

            if ((localtime(&file_info.st_ctime)->tm_year + 1900) <= 1980)
                continue;

            if (strlen(entry->d_name) != 6)
                continue;

            if (file_info.st_gid != 0 || file_info.st_uid != 0)
                continue;

            if ((file_info.st_mode & 07777) != 0600)
                continue;

            if (S_ISCHR(file_info.st_mode) || S_ISBLK(file_info.st_mode))
            {
                if (file_info.st_gid == 0 && file_info.st_uid == 0)
                {
                    printf("%s\n", file_path);
                    char* devpath = (char*)malloc(32);
                    strcpy(devpath, file_path);
                    closedir(dir);
                    return devpath;
                }
            }
        }
        closedir(dir);
        return NULL;
    }

    char* proc_hide_Sch()
    {
        const char* command = "dir=$(ls -l /proc/*/exe 2>/dev/null | grep -E '/data/[^/]* \\(deleted\\)' | sed 's/ /\\n/g' | grep '/proc' | sed 's/\\/[^/]*$//g');if [[ \"$dir\" ]]; then sbwj=$(head -n 1 \"$dir/comm\");open_file=\"\";for file in \"$dir\"/fd/*; do link=$(readlink \"$file\");if [[ \"$link\" == \"/dev/$sbwj (deleted)\" ]]; then open_file=\"$file\";break;fi;done;if [[ -n \"$open_file\" ]]; then nhjd=$(echo \"$open_file\");sbid=$(ls -L -l \"$nhjd\" | sed 's/\\([^,]*\\).*/\\1/' | sed 's/.*root //');echo \"/dev/$sbwj\";rm -rf \"/dev/$sbwj\";mknod \"/dev/$sbwj\" c \"$sbid\" 0;fi;fi;";
        FILE* file = popen(command, "r");
        if (file == NULL)
        {
            return NULL;
        }
        static char result[512];
        if (fgets(result, sizeof(result), file) == NULL)
        {
            return NULL;
        }
        pclose(file);
        result[strlen(result) - 1] = '\0';
        return result;
    }

    void netlink_dit()
    {
        memset(&dest_addr, 0, sizeof(dest_addr));
        dest_addr.nl_family = AF_NETLINK;
        dest_addr.nl_pid = 0; // 内核
        dest_addr.nl_groups = 0;

        nlh = (struct nlmsghdr*)malloc(NLMSG_SPACE(MAX_PAYLOAD));
        if (!nlh)
        {
            perror("malloc");
            exit(1);
        }
        memset(nlh, 0, NLMSG_SPACE(MAX_PAYLOAD));
        nlh->nlmsg_len = NLMSG_SPACE(MAX_PAYLOAD);
        nlh->nlmsg_flags = 0;

        iov.iov_base = (void*)nlh;
        iov.iov_len = nlh->nlmsg_len;

        msg.msg_name = (void*)&dest_addr;
        msg.msg_namelen = sizeof(dest_addr);
        msg.msg_iov = &iov;
        msg.msg_iovlen = 1;
    }

    int ioctl_str(const char* path)
    {
        int bsf = open(path, O_RDWR);
        if (bsf == -1)
        {
            return -1;
        }
        return bsf;
    }

public:
int 选择值 = -1;

Drivers()
{


// ... 你的其它成员/头文件/类定义 ...

fd = -1;
sock_fd = -1;
nlh = NULL;

printf("\033[92m");
printf("┌───────────────────────────────────┐\n");
printf("│           驱动选择面板            │\n");
printf("└───────────────────────────────────┘\n");
printf("\033[97m");

const char* 驱动名表[20] = {
    "rt hook",   // 0
    "unknown",   // 1
    "proc",      // 2
    "netlink",   // 3
    "qx",        // 4
    "rt dev",    // 5
    "kpm",       // 6
    "TwT",       // 7
    "LinYu",     // 8
    "LinYu",     // 9
    "kpm",       // 10
    "LinYu",     // 11
    "DitPro_KPM",// 12
    "orange_driver",// 13
    "kpm",       // 14
    "DitPro_KO", // 15
    "Paradise",  // 16
    "LQ",        // 17
    "Kairos",    // 18
    "Kairos"     // 19
};

// ===== 一个小工具：在子进程里“探测构造”，避免内部 exit() 干死主进程 =====
auto fork_probe = [](auto probe_fn) -> bool {
    pid_t pid = fork();
    if (pid == 0) {
        // 子进程：只做探测。任何 exit/abort 只会影响子进程
        bool ok = false;
        try {
            ok = probe_fn();
        } catch (...) {
            ok = false;
        }
        _exit(ok ? 0 : 1);
    }
    if (pid < 0) {
        // fork 失败
        return false;
    }

    int status = 0;
    if (waitpid(pid, &status, 0) < 0) {
        return false;
    }

    // 只有“正常退出且返回码为0”算成功
    return (WIFEXITED(status) && WEXITSTATUS(status) == 0);
};

auto 初始化驱动 = [&](int value, bool use_probe) -> bool {
    选择值 = value;

    if (选择值 == 0)
    {
        bool probe_ok = !use_probe || fork_probe([&]() -> bool {
            if (!DetectHookDriver())
                return false;
            int test_fd = socket(AF_INET, SOCK_DGRAM, 0);
            if (test_fd < 0)
                return false;
            close(test_fd);
            return true;
        });

        if (!probe_ok)
            return false;

        sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
        return sock_fd >= 0;
    }
    else if (选择值 == 5)
    {
        char* Devstr = this->dev_Sch();
        if (!Devstr)
            return false;

        fd = this->ioctl_str(Devstr);
        free(Devstr);
        return fd >= 0;
    }
    else if (选择值 == 6 || 选择值 == 10 || 选择值 == 14)
    {
        bool probe_ok = !use_probe || fork_probe([&]() -> bool {
            Driver* test = new Driver();
            if (!test) return false;
            delete test;
            return true;
        });

        if (!probe_ok)
            return false;

        kma = new Driver();
        return kma != nullptr;
    }
    else if (选择值 == 7)
    {
        bool probe_ok = !use_probe || fork_probe([&]() -> bool {
            twtDriver* test = new twtDriver();
            if (!test) return false;
            delete test;
            return true;
        });

        if (!probe_ok)
            return false;

        twt_driver = new twtDriver();
        return twt_driver != nullptr;
    }
    else if (选择值 == 8 || 选择值 == 9 || 选择值 == 11)
    {
        bool probe_ok = !use_probe || fork_probe([&]() -> bool {
            LinYu_Kernel* test = new LinYu_Kernel(
                (char*)"yazi",
                (char*)"282145762qq"
            );
            if (!test) return false;
            delete test;
            return true;
        });

        if (!probe_ok)
            return false;

        linyu_driver = new LinYu_Kernel(
            (char*)"yazi",
            (char*)"282145762qq"
        );
        return linyu_driver != nullptr;
    }
    else if (IsParadiseDriver(选择值))
    {
        bool probe_ok = !use_probe || fork_probe([&]() -> bool {
            paradise_driver* test = new paradise_driver();
            if (!test) return false;
            delete test;
            return true;
        });

        if (!probe_ok)
            return false;

        paradise_driver_tool = new paradise_driver();
        return paradise_driver_tool != nullptr;
    }
    else if (IsLQDriver(选择值))
    {
        bool probe_ok = !use_probe || fork_probe([&]() -> bool {
            LQ_driver* test = new LQ_driver();
            bool ok = test && test->is_connected();
            delete test;
            return ok;
        });

        if (!probe_ok)
            return false;

        lq_driver_tool = new LQ_driver();
        return lq_driver_tool != nullptr && lq_driver_tool->is_connected();
    }
    else if (IsDitProDriver(选择值))
    {
        bool probe_ok = !use_probe || fork_probe([&]() -> bool {
            auto test = std::make_unique<DitProKpmDriver>();
            static uint32_t probe_mode = 1;
            static bool probe_cpuaddr = true;
            test->mode = &probe_mode;
            test->cpuaddr = &probe_cpuaddr;
            test->DriverInput = (选择值 == 15) ? 1 : 0;
            test->start_drivers(test->DriverInput);
            return true;
        });

        if (!probe_ok)
            return false;

        ditpro_kpm_driver = std::make_unique<DitProKpmDriver>();
        static uint32_t g_mode = 1;
        static bool g_cpuaddr = true;
        ditpro_kpm_driver->mode = &g_mode;
        ditpro_kpm_driver->cpuaddr = &g_cpuaddr;
        ditpro_kpm_driver->DriverInput = (选择值 == 15) ? 1 : 0;
    ditpro_kpm_driver->start_drivers(ditpro_kpm_driver->DriverInput);
    return true;
}
    else if (IsTimeDriver(选择值))
    {
        if (TIME_Driver == nullptr)
            return false;
        if (!TIME_Driver->IsConnected() && !TIME_Driver->Init())
            return false;
        time_driver = TIME_Driver;
        return true;
    }
    else if (选择值 == 13)
    {
        bool probe_ok = !use_probe || fork_probe([&]() -> bool {
            OrangeKernel* test = new OrangeKernel("ORANGINECLJP7MCSLA2XJSUHDJQBU5ZL");
            if (!test) return false;
            delete test;
            return true;
        });

        if (!probe_ok)
            return false;

        OrangeKernelTool = new OrangeKernel("ORANGINECLJP7MCSLA2XJSUHDJQBU5ZL");
        return OrangeKernelTool != nullptr;
    }

    return false;
};

int 配置选择值 = 11;
bool 有保存驱动配置 = DriverConfigReadInt(kDriverSelectConfigPath, 配置选择值) && IsValidConfiguredDriverValue(配置选择值);
if (!有保存驱动配置)
    配置选择值 = 11;

{
    printf("\033[93m[AUTO]\033[0m 使用%s驱动配置: %s / %s\n",
           有保存驱动配置 ? "已保存" : "默认",
           GetDriverDisplayName(配置选择值),
           GetDriverReadDisplayName(配置选择值));

    if (初始化驱动(配置选择值, true))
    {
        printf("\033[93m[AUTO]\033[0m %s 驱动加载成功\n", 驱动名表[选择值]);
        return;
    }

    printf("\033[91m[提示]\033[0m 当前选择的 %s 驱动未刷入，请先刷入这个驱动，或者选择其他驱动\n",
           GetDriverDisplayName(配置选择值));
}

    /*
        显示顺序 → 原始选择值 映射表
        显示编号从 1 开始
        新顺序：8，9，11，7，6，10，14，0，12，15，16，13，5，17，18，19
    */
    int 显示到真实选择值[] = {
        8,   // [1]
        9,   // [2]
        11,  // [3]
        7,   // [4]
        6,   // [5]
        10,  // [6]
        14,   // [7]
        0,    // [8]
        12,   // [9]
        15,   // [10]
        16,   // [11]
        13,   // [12]
        5,    // [13]
        17,   // [14]
        18,   // [15] Kairos 普通读取
        19    // [16] Kairos 快速读取
    };

    // ===== 显示菜单（顺序就是上面的数组顺序）=====
      printf("\033[91m");

    printf("  🛡️ [1] %-14s 驱动 (方案1 推荐)\n", "LinYu");
    printf("  🛡️ [2] %-14s 驱动 (方案2 推荐)\n", "LinYu");
    printf("  🛡️ [3] %-14s 驱动 (方案3 无敌推荐)\n", "LinYu");
    printf("  🛡️ [4] %-14s 驱动 (推荐)\n", "TwT");
    printf("  🛡️ [5] %-14s 驱动 (硬件读取)\n", "Kma");
    printf("  🛡️ [6] %-14s 驱动 (内核读取 推荐)\n", "Kma");  
    printf("  🛡️ [7] %-14s 驱动 (无缓存读取 推荐)\n", "Kma");
    printf("  🛡️ [8] %-14s 驱动 (推荐)\n", "Rt Hook");
    printf("  🛡️ [9] %-14s 驱动 (推荐)\n", "Ditpro_Kpm");
    printf("  🛡️ [10] %-14s 驱动 (推荐)\n", "Ditpro_Ko");
    printf("  🛡️ [11] %-15s 驱动 (推荐)\n", "Paradise");
    printf("  🛡️ [12] %-15s 驱动 (推荐)\n", "橘子");
    printf("  🛡️ [13] %-15s 驱动 (推荐)\n", "Rt Dev");
    printf("  🛡️ [14] %-15s 驱动 (推荐)\n", "LQ");
    printf("  🛡️ [15] %-15s 驱动 (普通读取)\n", "Kairos");
    printf("  🛡️ [16] %-15s 驱动 (快速读取)\n", "Kairos");
    
    printf("\033[94m");
    printf("\n请输入选择编号 ➤ ");
    printf("\033[0m");

    int 显示选择 = -1;
    scanf("%d", &显示选择);

    int 显示数量 = sizeof(显示到真实选择值) / sizeof(显示到真实选择值[0]);

    if (显示选择 < 1 || 显示选择 > 显示数量) {
        printf("选择无效\n");
        return;
    }

    // ⭐ 核心：映射回原来的选择值（你后面代码继续用这个）
    选择值 = 显示到真实选择值[显示选择 - 1];


        if (选择值 == 0)
        {
        printf("\033[91m");  //
           // printf("rt hook(过检测)\n");
        }
        else if (选择值 == 1)
        {
         //   printf("ditpro 驱动 ditpro drivers\n");
        }
        else if (选择值 == 2)
        {
         //   printf("proc 驱动 proc drivers\n");
            char* Procstr = this->proc_Sch();
            if (Procstr == NULL)
            {
                printf("未寻找到proc方案驱动\n");
                exit(1);
            }
            else
            {
                fd = this->ioctl_str(Procstr);
                if (fd > 0)
                {
                    printf("proc方案驱动 %s\n", Procstr);
                }
            }
            free(Procstr);
        }
        else if (选择值 == 3)
        {
            sock_fd = socket(PF_NETLINK, SOCK_RAW, 17);
            if (sock_fd < 0)
            {
              //  printf("未寻找到netlink方案驱动\n");
                exit(1);
            }
            else
            {
                this->netlink_dit();
              //  printf("dit 驱动\n");
            }
        }
        else if (选择值 == 4)
        {
          //  printf("qx 驱动\n");
            char* Proc_H = this->proc_hide_Sch();
            if (Proc_H == NULL)
            {
            //    printf("未寻找到qx驱动\n");
                exit(1);
            }
            else
            {
                fd = this->ioctl_str(Proc_H);
                if (fd > 0)
                {
                    printf("被删除的dev方案驱动 %s\n", Proc_H);
                    unlink(Proc_H);
                }
            }
            free(Proc_H);
        }
        else if (选择值 == 5)
        {
         //   printf("dev 方案 dev drivers\n");
            char* Devstr = this->dev_Sch();
            if (Devstr == NULL)
            {
                printf("未寻找到dev节点\n");
                exit(1);
            }
            else
            {
                fd = this->ioctl_str(Devstr);
                if (fd > 0)
                {
               //     printf("dev方案驱动 %s\n", Devstr);
                }
            }
            free(Devstr);
        }
        else if (选择值 == 6||选择值 == 10  || 选择值 == 14)
        {
       // kpm_driver = std::make_unique<Driver>();
           kma = new Driver();
            printf("已初始化kpm驱动\n");
  
            printf("\033[0m");
            // printf("-----------------------\n");
            // printf("请选择读取方式,输入1或2:");
            // scanf("%d", &kpm_read_type);
            // if (kpm_read_type != 1 && kpm_read_type != 2)
            // {
            // 	printf("输入错误,请重新输入");
            // 	exit(0);
            // }
        }
         else if (选择值 == 8 || 选择值 == 9|| 选择值 == 11)
{
    linyu_driver = new LinYu_Kernel(
        (char*)"yazi",     // 你的 LinYu name
        (char*)"282145762qq"       // 你的 LinYu key
    );
    printf("已初始化 LinYu 驱动\n");
}
    /*    else if (选择值 == 7)
        {
            printf("橘子驱动6.0\n");
            OrangeKernelTool = new OrangeKernel((char*)"", (char*)"");
        }*/
        else if (选择值 == 7)
        {
         //   printf("TwT驱动\n");
            twt_driver = new twtDriver();
        }
        else if (IsParadiseDriver(选择值))
        {
            paradise_driver_tool = new paradise_driver();
            printf("已初始化 Paradise 驱动\n");
        }
        else if (IsLQDriver(选择值))
        {
            lq_driver_tool = new LQ_driver();
            if (!lq_driver_tool->is_connected())
            {
                printf("LQ 驱动未连接，请确认 LQ.ko 已加载\n");
                exit(1);
            }
            printf("已初始化 LQ 驱动\n");
        }
        else if (IsDitProDriver(选择值))
{
    ditpro_kpm_driver = std::make_unique<DitProKpmDriver>();
    static uint32_t g_mode = 1;
    static bool g_cpuaddr = true;

    ditpro_kpm_driver->mode = &g_mode;
    ditpro_kpm_driver->cpuaddr = &g_cpuaddr;
    ditpro_kpm_driver->DriverInput = (选择值 == 15) ? 1 : 0;
    ditpro_kpm_driver->start_drivers(ditpro_kpm_driver->DriverInput);

    printf("已初始化 %s 驱动\n", 选择值 == 15 ? "DitPro KO" : "DitPro KPM");
}
        else if (IsTimeDriver(选择值))
        {
            time_driver = TIME_Driver;
            if (time_driver == nullptr || !time_driver->Init())
            {
                printf("Kairos 驱动未连接\n");
                exit(1);
            }
            printf("已初始化 Kairos 驱动（支持内存读写与内核触摸）\n");
        }
        else if (选择值 == 13)
        {
  //    OrangeKernelTool = std::make_unique<OrangeKernel>((char*)"ORANGINECLJP7MCSLA2XJSUHDJQBU5ZL");
      OrangeKernelTool = new OrangeKernel("ORANGINECLJP7MCSLA2XJSUHDJQBU5ZL");
        }
        else
        {
            printf("输入错误,请重新输入\n");
            exit(1);
        }
        

    }

    void init_pid(pid_t pid, bool touch = false)
    {
        if (this->选择值 == 6 || this->选择值 == 10 || this->选择值 == 14)
        {
            kpm_driver->initpid(pid);
        }
       else if (this->选择值 == 8 || this->选择值 == 9||this->选择值 == 11)
{
    linyu_driver->initialize(pid);
    this->pid = pid;

}
       else if (this->选择值 == 13)
        {
            OrangeKernelTool->DockOrangeKernel(pid,touch);
        }
else if (IsParadiseDriver(this->选择值))
{
    paradise_driver_tool->initialize(pid);
    this->pid = pid;
}
else if (IsLQDriver(this->选择值))
{
    lq_driver_tool->initialize(pid);
    this->pid = pid;
}
else if (IsDitProDriver(this->选择值))
{
    ditpro_kpm_driver->init_pid(pid);
    this->pid = pid;
}
        else if (IsTimeDriver(this->选择值))
        {
            // TimeDriver 的内存接口每次显式传入 pid；触摸则在屏幕尺寸就绪后初始化。
            this->pid = pid;
            if (touch)
                InitTimeDriverTouchOnce(true);
        }


     /*   else if (this->选择值 == 7)
        {
            OrangeKernelTool->DockOrangeKernel(pid, touch);
        }*/
        else if (this->选择值 == 7)
        {
            twt_driver->initialize(pid);
            this->pid = pid;
        }
        else
        {
            this->pid = pid;
        }
    }
/*bool TouchBypass(const char* pkgName) // 过触摸检测
{
    if (选择值 == 12)
    {
        return (ditpro_kpm_driver->tscape_input(pkgName) == 0);
    }
    return false;
}*/

    bool read(uintptr_t addr, void* buffer, size_t size)
    {
    if (IsTimeDriver(this->选择值))
    {
        if (TIME_Driver == nullptr)
            return false;
        if (this->选择值 == 19)
            return TIME_Driver->Read_Memory_Fast(this->pid, addr, buffer, size);
        return TIME_Driver->Read_Memory(this->pid, addr, buffer, size);
    }
    else if (this->选择值 == 8 || this->选择值 == 9||this->选择值 == 11)
{
    return linyu_driver->read(addr, buffer, size);
}
    else if (IsParadiseDriver(this->选择值))
{
    return paradise_driver_tool->read(addr, buffer, size);
}
    else if (IsLQDriver(this->选择值))
{
    return lq_driver_tool->read(addr, buffer, size);
}
     else if (this->选择值 == 3)
        {
            struct Memory_uct ptr;
            void* uctaddr = &ptr;
            ptr.addr = addr;
            ptr.buffer = buffer;
            ptr.pid = this->pid;
            ptr.read_write = 0x400;
            ptr.size = size;
            int bytelen = 8;
            char* source = (char*)&uctaddr;
            char* target = (char*)NLMSG_DATA(nlh);
            if (source == NULL || target == NULL)
                return false;
            while (bytelen--)
            {
                *target++ = *source++;
            }
            if (sendmsg(sock_fd, &msg, 0) < 0)
            {
                return false;
            }
        }
        if (IsDitProDriver(this->选择值))
{
    return ditpro_kpm_driver->read(addr, buffer, size);
}
        else if (this->选择值 == 1)
        {
            struct Ditpro_uct ptr;
            ptr.read_write = 0x400;
            ptr.addr = addr;
            ptr.buffer = buffer;
            ptr.wendi = 616;
            ptr.pid = this->pid;
            ptr.size = size;
            if (syscall(SYS_lookup_dcookie, &ptr))
            {
                return true;
            }
        }
        else if (this->选择值 == 0)
        {
            COPY_MEMORY cm;
            cm.pid = this->pid;
            cm.addr = addr;
            cm.buffer = buffer;
            cm.size = size;
            if (ioctl(fd, 601, &cm) != 0)
            {
                return false;
            }
        }
        else if (this->选择值 == 4)
        {
            addr = addr & 0xFFFFFFFFFFFF;
            COPY_MEMORY cm;
            cm.pid = this->pid;
            cm.addr = addr;
            cm.buffer = buffer;
            cm.size = size;
            if (ioctl(fd, OP_READ_MEM, &cm) != 0)
            {
                return false;
            }
        }
        else
        {
            COPY_MEMORY cm;
            cm.pid = this->pid;
            cm.addr = addr;
            cm.buffer = buffer;
            cm.size = size;
            if (ioctl(fd, OP_READ_MEM, &cm) != 0)
            {
                return false;
            }
        }

        return true;
    }

    template <typename T>
    T read(uintptr_t addr)
    {
        if (IsTimeDriver(this->选择值))
        {
            T res{};
            const bool ok = (TIME_Driver != nullptr) &&
                (this->选择值 == 19
                    ? TIME_Driver->Read_Memory_Fast(this->pid, addr, &res, sizeof(T))
                    : TIME_Driver->Read_Memory(this->pid, addr, &res, sizeof(T)));
            if (ok)
                return res;
        }
        else if (this->选择值 == 6)
        {
          /*  T res;
            if (kpm_driver->read_safe<uintptr_t>(addr))
                return res;*/
                return kpm_driver->read_safe<T>(addr);
        }
        else if (this->选择值 == 10)
        {
            T res;
            if (kpm_driver->read(addr, &res, sizeof(T)))
                return res;
        }
        else if (this->选择值 == 14)
        {
            T res;
            if (kpm_driver->read_nocache(addr, &res, sizeof(T)))
                return res;
        }
        else if (IsParadiseDriver(this->选择值))
{
    return paradise_driver_tool->read<T>(addr);
}
        else if (IsLQDriver(this->选择值))
{
    return lq_driver_tool->read<T>(addr);
}
        else if (IsDitProDriver(this->选择值))
{
    return ditpro_kpm_driver->read<T>(addr);
}
       else if (this->选择值 == 8)
{
    return linyu_driver->read<T>(addr);
}
        else if (this->选择值 == 9)
{
    return linyu_driver->read_safe<T>(addr);
}
else if (this->选择值 == 11)
{
    return linyu_driver->read_fast<T>(addr);
}
   else if (this->选择值 == 13)
        {
            T res;
            if (OrangeKernelTool->Read(addr, &res, sizeof(T)))
                return res;
        }
      /*  else if (this->选择值 == 7)
        {
            T res;
            if (OrangeKernelTool->Read(addr, &res, sizeof(T)))
                return res;
        }*/
        else if (this->选择值 == 7)
        {
            T res;
            if (twt_driver->read(addr, &res, sizeof(T)))

                return res;
        }

        else
        {
            T res;
            if (this->read(addr, &res, sizeof(T)))
                return res;
        }
        return {};
    }


    bool write(uintptr_t addr, void* buffer, size_t size)
    {
        if (IsTimeDriver(this->选择值))
        {
            return TIME_Driver != nullptr && TIME_Driver->Write_Memory(this->pid, addr, buffer, size);
        }
        if (this->选择值 == 3)
        {
            struct Memory_uct ptr;
            void* uctaddr = &ptr;
            ptr.addr = addr;
            ptr.buffer = buffer;
            ptr.pid = this->pid;
            ptr.read_write = 0x200;
            ptr.size = size;
            int bytelen = 8;
            char* source = (char*)&uctaddr;
            char* target = (char*)NLMSG_DATA(nlh);
            if (source == NULL || target == NULL)
                return false;
            while (bytelen--)
            {
                *target++ = *source++;
            }
            if (sendmsg(sock_fd, &msg, 0) < 0)
            {
                return false;
            }
        }
        if (IsParadiseDriver(this->选择值))
{
    return paradise_driver_tool->write(addr, buffer, size);
}
        if (IsLQDriver(this->选择值))
{
    return lq_driver_tool->write(addr, buffer, size);
}
        if (IsDitProDriver(this->选择值))
{
    return ditpro_kpm_driver->write(addr, buffer, size);
}
        else if (this->选择值 == 1)
        {
            struct Ditpro_uct ptr;
            ptr.read_write = 0x200;
            ptr.addr = addr;
            ptr.buffer = buffer;
            ptr.wendi = 616;
            ptr.pid = this->pid;
            ptr.size = size;
            if (syscall(SYS_lookup_dcookie, &ptr))
            {
                return true;
            }
        }
        else if (this->选择值 == 0)
        {
            COPY_MEMORY cm;
            cm.pid = this->pid;
            cm.addr = addr;
            cm.buffer = buffer;
            cm.size = size;
            if (ioctl(fd, 602, &cm) != 0)
            {
                return false;
            }
        }
        else
        {
            COPY_MEMORY cm;
            cm.pid = this->pid;
            cm.addr = addr;
            cm.buffer = buffer;
            cm.size = size;
            if (ioctl(fd, OP_WRITE_MEM, &cm) != 0)
            {
                return false;
            }
        }
        return true;
    }

    template <typename T>
    bool WriteAddress(uintptr_t addr, T value)
    {
        char lj[64];
        int handle;
        sprintf(lj, "/proc/%d/mem", this->pid);
        handle = open(lj, O_RDWR);
        if (handle == -1)
        {
            close(handle);
            return false;
        }
        lseek(handle, 0, SEEK_SET);
        pwrite64(handle, &value, sizeof(T), addr);
        close(handle);
        return true;
    }

    template <typename T>
    bool write(uintptr_t addr, T value)
    {
        if (IsTimeDriver(this->选择值))
        {
            return TIME_Driver != nullptr && TIME_Driver->Write_Memory(this->pid, addr, &value, sizeof(T));
        }
        else if (this->选择值 == 6||this->选择值 == 10 ||this->选择值 == 14)
        {
            return kpm_driver->write(addr, &value, sizeof(T));
        
        }
        else if (IsParadiseDriver(this->选择值))
{
    return paradise_driver_tool->write<T>(addr, value);
}
        else if (IsLQDriver(this->选择值))
{
    return lq_driver_tool->write<T>(addr, value);
}
        else if (this->选择值 == 8 || this->选择值 == 9||this->选择值 == 11)
{
    return linyu_driver->write<T>(addr, value);
}
      /*  else if (this->选择值 == 7)
        {
            return OrangeKernelTool->Write(addr, &value, sizeof(T));，
        }*/
        else if (this->选择值 == 7)
        {
            return WriteAddress<T>(addr, value);
        
        }
                else if (this->选择值 == 13)
        {
            return OrangeKernelTool->Write(addr, &value, sizeof(T));
        }
        else if (IsDitProDriver(this->选择值))
{
    return ditpro_kpm_driver->write<T>(addr, value);
}

        else
        {
            return this->write(addr, &value, sizeof(T));
        }
    }

    ~Drivers()
    {
        if (sock_fd != -1)
            close(sock_fd);
        if (nlh != NULL)
            free(nlh);
        if (fd > 0)
        {
            close(fd);
        }
        if (IsTimeDriver(this->选择值) && TIME_Driver != nullptr)
        {
            TIME_Driver->Touch_Cleanup();
            TIME_Driver_Exit();
        }
    }

    pid_t getPid(char* name)
    {
        pid_t pid = 0;
        if (this->选择值 == 6|| this->选择值 == 10 ||this->选择值 == 14)
        {
            pid = kpm_driver->get_pid(name);
            return pid;
        }
      else if (IsParadiseDriver(this->选择值))
{
    return paradise_driver_tool->get_pid(name);
}
      else if (IsLQDriver(this->选择值))
{
    return lq_driver_tool->get_pid(name);
}
      else if (IsDitProDriver(this->选择值))
{
    return ditpro_kpm_driver->getPid(name);
}
      else if (IsTimeDriver(this->选择值))
      {
          // TimeDriver 没有按包名查 PID 的接口，沿用 userspace pidof 兜底。
          FILE* fp = popen((std::string("pidof ") + name).c_str(), "r");
          if (fp != nullptr)
          {
              fscanf(fp, "%d", &pid);
              pclose(fp);
          }
          return pid;
      }
        else
        {
            FILE* fp;
            char cmd[0x100] = "pidof ";
            strcat(cmd, name);
            fp = popen(cmd, "r");
            fscanf(fp, "%d", &pid);
            pclose(fp);
            return pid;
        }
    }

    uintptr_t getModuleBase(int pid, const char* name)
    {
    if (this->选择值 == 8 || this->选择值 == 9||this->选择值 == 11)
    {
        return linyu_driver->Get_ModuleBase((char*)name);
    }
    else if (IsParadiseDriver(this->选择值))
    {
        return paradise_driver_tool->get_module_base(name);
    }
    else if (IsLQDriver(this->选择值))
    {
        return lq_driver_tool->get_module_base(name);
    }
    else if (IsTimeDriver(this->选择值))
    {
        return TIME_Driver != nullptr ? TIME_Driver->Get_Module_Base(pid, name) : 0;
    }
    else if (this->选择值 != 0)
        {
            FILE* fp;
            long addr = 0;
            char* pch;
            char filename[64];
            char line[1024];
            snprintf(filename, sizeof(filename), "/proc/%d/maps", pid);
            fp = fopen(filename, "r");
            if (fp != NULL)
            {
                while (fgets(line, sizeof(line), fp))
                {
                    if (strstr(line, name))
                    {
                        pch = strtok(line, "-");
                        addr = strtoul(pch, NULL, 16);
                        if (addr == 0x8000)
                            addr = 0;
                        break;
                    }
                }
                fclose(fp);
            }
            return addr;
        }
        else
        {
            MODULE_BASE_
                mb;
            char buf[0x100];
            strcpy(buf, name);
            mb.pid = pid;
            mb.name = buf;
            if (ioctl(fd, 603, &mb) != 0)
            {
                return 0;
            }
            return mb.base;
        }
    }

    uintptr_t getModuleBaseBss(int pid, const char* name)
    {
        if (this->选择值 != 999)
        {
            FILE* fp = NULL;
            int cnt = 0;
            long start = 0;
            char tmp[256];
            char fname[128];

            // 构建文件名
            snprintf(fname, sizeof(fname), "/proc/%d/maps", pid);

            // 打开文件
            fp = fopen(fname, "r");
            if (fp == NULL)
            {
                perror("找不到游戏进程");
                return 0; // 返回0表示失败
            }

            // 读取文件内容
            while (fgets(tmp, sizeof(tmp), fp))
            {
                if (cnt == 1)
                {
                    if (strstr(tmp, "[anon:.bss]") != NULL)
                    {
                        sscanf(tmp, "%lx-%*lx", &start);
                        break;
                    }
                    else
                    {
                        cnt = 0;
                    }
                }
                if (strstr(tmp, name) != NULL)
                {
                    cnt = 1;
                }
            }

            // 关闭文件
            fclose(fp);

            return start;
        }
        else
        {
            MODULE_BASE_ mb;
            char buf[0x100];
            strcpy(buf, name);
            mb.pid = pid;
            mb.name = buf;
            if (ioctl(fd, 603, &mb) != 0)
            {
                return 0;
            }
            return mb.base;
        }
    }
};

//--------------------------------------------------------

extern Drivers* driver;
// 获取 driver 实例的函数
Drivers* GetDriver();
inline uintptr_t getPtr(uintptr_t addr)
{
    uintptr_t ptr = 0;

    if (driver->选择值 == 6)
    {
        //if (kpm_driver->read_safe<uintptr_t>(addr))
        //    return ptr;
        return kpm_driver->read_safe<uintptr_t>(addr);
        
    }
    else if (driver->选择值 == 10)
    {
        if (kpm_driver->read(addr, &ptr, sizeof(ptr)))
            return ptr;
    }
        else if (driver->选择值 == 14)
    {
        if (kpm_driver->read_nocache(addr, &ptr, sizeof(ptr)))
            return ptr;
    }
    else if (driver->选择值 == 7)
    {
        if (twt_driver->read(addr, &ptr, sizeof(ptr)))
            return ptr;
    }
    else if (driver->选择值 == 8)
    {
        // LinYu 普通读
        return linyu_driver->read<uintptr_t>(addr);
    }
    else if (driver->选择值 == 9)
    {
        // ⭐ LinYu 安全读
        return linyu_driver->read_safe<uintptr_t>(addr);
    }
    else if (driver->选择值 == 11)
    {
        // ⭐ LinYu 快速读
        return linyu_driver->read_fast<uintptr_t>(addr);
    }
    else if (IsParadiseDriver(driver->选择值))
    {
        return paradise_driver_tool->read<uintptr_t>(addr);
    }
    else if (IsLQDriver(driver->选择值))
    {
        return lq_driver_tool->read<uintptr_t>(addr);
    }
    else if (IsDitProDriver(driver->选择值))
    {
        if (ditpro_kpm_driver->read(addr, &ptr, sizeof(ptr)))
            return ptr;
    }
        else if (driver->选择值 == 13)
    {
        if (OrangeKernelTool->Read(addr, &ptr, sizeof(ptr)))
            return ptr;
    }
    else
    {
        if (driver->read(addr, &ptr, sizeof(ptr)))
            return ptr;
    }

    return ptr;
}
inline int getInt(uintptr_t addr)
{
    int var = 0;

    if (driver->选择值 == 6)
    {
       return kpm_driver->read_safe<int>(addr);
    }
    else if (driver->选择值 == 10)
    {
        if (kpm_driver->read(addr, &var, 4))
            return var;
    }
        else if (driver->选择值 == 14)
    {
        if (kpm_driver->read_nocache(addr, &var, 4))
            return var;
    }
    else if (driver->选择值 == 7)
    {
        if (twt_driver->read(addr, &var, 4))
            return var;
    }
    else if (driver->选择值 == 8)
    {
        return linyu_driver->read<int>(addr);
    }
    else if (driver->选择值 == 9)
    {
        // ⭐ LinYu 安全读
        return linyu_driver->read_safe<int>(addr);
    }
    else if (driver->选择值 == 11)
    {
        // ⭐ LinYu 快速读
        return linyu_driver->read_fast<int>(addr);
    }
    else if (IsParadiseDriver(driver->选择值))
    {
        return paradise_driver_tool->read<int>(addr);
    }
    else if (IsLQDriver(driver->选择值))
    {
        return lq_driver_tool->read<int>(addr);
    }
    else if (IsDitProDriver(driver->选择值))
    {
        if (ditpro_kpm_driver->read(addr, &var, 4))
            return var;
    }
    else if (driver->选择值 == 13)
    {
        if (OrangeKernelTool->Read(addr, &var, 4))
            return var;
    }
    else
    {
        if (driver->read(addr, &var, 4))
            return var;
    }

    return var;
}
inline float getFloat(uintptr_t addr)
{
    float var = 0.0f;

    if (driver->选择值 == 6)
    {
       return kpm_driver->read_safe<float>(addr);
    }
    else if (driver->选择值 == 10)
    {
        if (kpm_driver->read(addr, &var, 4))
            return var;
    }
    else if (driver->选择值 == 14)
    {
        if (kpm_driver->read_nocache(addr, &var, 4))
            return var;
    }
    else if (driver->选择值 == 7)
    {
        if (twt_driver->read(addr, &var, 4))
            return var;
    }
    else if (driver->选择值 == 8)
    {
        return linyu_driver->read<float>(addr);
    }
    else if (driver->选择值 == 9)
    {
        // ⭐ LinYu 安全读
        return linyu_driver->read_safe<float>(addr);
    }
    else if (driver->选择值 == 11)
    {
        // ⭐ LinYu 快速读
        return linyu_driver->read_fast<float>(addr);
    }
    else if (IsParadiseDriver(driver->选择值))
    {
        return paradise_driver_tool->read<float>(addr);
    }
    else if (IsLQDriver(driver->选择值))
    {
        return lq_driver_tool->read<float>(addr);
    }
    else if (IsDitProDriver(driver->选择值))
    {
        if (ditpro_kpm_driver->read(addr, &var, 4))
            return var;
    }
        else if (driver->选择值 == 13)
    {
        if (OrangeKernelTool->Read(addr, &var, 4))
            return var;
    }
    else
    {
        if (driver->read(addr, &var, 4))
            return var;
    }

    return var;
}

#endif
