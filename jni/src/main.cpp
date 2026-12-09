#include "draw.h"    //绘制套
#include "AndroidImgui.h"     //创建绘制套
#include "GraphicsManager.h" //获取 当前渲染模式
#include "My_Utils/音量控制.h"
#include "My_Utils/手指控制.h"
#include "My_Utils/隐藏进程名称.h"
#include "My_Utils/timer.h"
#include "My_Utils/文件校验.h"
extern char cmdC[512];
extern char crc[560];
#include "My_Utils/二进制还原.h"
#include "My_Utils/CRC.h"
#include "My_Utils/Socket.h"
#include "My_Utils/代码防御.h"
#include "My_Utils/ProcessHide.h"
#include "My_Utils/SurfaceHider.h"
#include "Android_draw/Confing.h"
#include "Android_draw/RuntimePaths.h"
#include "ImGui/My_font/gui_icon.h"
#include "启动弹窗.h"
#include "CPURender/CPUUI.h"
#include "CPURender/CPUDrawList.h"
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include "anti_ida.h"
#include "safe.hpp"
#include <thread>

//#include "program_monitor.h"
// 前向声明需要的函数，避免重复定义
bool IconButtonCentered(const char* icon, const ImVec2& size, const char* tooltip);
bool TouchScrollWindow(const char* str_id, const ImVec2& size, bool border, std::function<void()> contentDraw);
int main(int argc, char *argv[]);
// 信号处理器 - 程序异常退出时清理
void signalHandler(int signum) {
    // 静默清理所有进程隐藏相关文件
    ProcessHide::cleanupOnStartup("/data/adb");
    ProcessHider::cleanupAllHiddenProcesses();
    
    // 恢复默认信号处理并重新发送信号
    signal(signum, SIG_DFL);
    raise(signum);
}

// 隐藏输出的包装函数
void executeWithHiddenOutput(std::function<void()> func) {
    // 刷新所有缓冲区
    fflush(stdout);
    fflush(stderr);
    
    // 保存原始的标准输出和错误输出
    int stdout_backup = dup(STDOUT_FILENO);
    int stderr_backup = dup(STDERR_FILENO);
    
    // 重定向输出到 /dev/null
    int devnull = open("/dev/null", O_WRONLY);
    if (devnull != -1) {
        dup2(devnull, STDOUT_FILENO);
        dup2(devnull, STDERR_FILENO);
        close(devnull);
    }
    
    // 同时重定向文件描述符1和2（防止直接写入）
    int devnull2 = open("/dev/null", O_WRONLY);
    if (devnull2 != -1) {
        dup2(devnull2, 1);
        dup2(devnull2, 2);
        close(devnull2);
    }
    
    // 执行函数
    func();
    
    // 刷新缓冲区
    fflush(stdout);
    fflush(stderr);
    
    // 恢复原始的标准输出和错误输出
    dup2(stdout_backup, STDOUT_FILENO);
    dup2(stderr_backup, STDERR_FILENO);
    dup2(stdout_backup, 1);
    dup2(stderr_backup, 2);
    close(stdout_backup);
    close(stderr_backup);
}

// 更激进的输出抑制函数
void executeWithCompleteOutputSuppression(std::function<void()> func) {
    // 保存所有可能的输出流
    FILE* stdout_backup = freopen("/dev/null", "w", stdout);
    FILE* stderr_backup = freopen("/dev/null", "w", stderr);
    
    // 执行函数
    func();
    
    // 恢复输出流（重新打开到终端）
    freopen("/proc/self/fd/1", "w", stdout);
    freopen("/proc/self/fd/2", "w", stderr);
}

using namespace std;

string processName;

timer FPS限制;
float FPF显示 = 0;

char cmd[512];
char cmdC[512];
char crc[560];

// 启动弹窗实例
StartupDialog startupDialog;

// ControlType 从 ConfigImpl.cpp 中导入
extern int ControlType; // 默认音量控制

    void 崩溃() {
    *((volatile int*)0) = 0;
    }

   
void check_newThread_SafeText() {
        SecuritySDK sdk_C;
        sdk_C.Anti_Memory_Mincore_SafeText(); // 执行SafeText检查
}

[[clang::annotate("+indgv +icall +indbr +fla +split +sub +antidebug +cfe +cie ^icall=3 ^indbr=3 ^indgv=3 ^split=3 ^sub=3 ^cfe=3 ^cie=3")]]
void test_upx_shell_check() {
    
        int result = GetIsUpx_inXsafeshell();
    
        if (result == 1) {
           
        } else {
       
        
        asmcode_exit(44);
        }
     
}

//[[clang::annotate("+indgv +icall +indbr +fla +split +sub +antidebug +cfe +cie ^icall=3 ^indbr=3 ^indgv=3 ^split=3 ^sub=3 ^cfe=3 ^cie=3")]]
// 使用模板混淆的main函数包装器
template<int N>
//__attribute__((section(".Zmain")))
[[clang::annotate("+indgv +icall +indbr +fla +split +sub +antidebug +cfe +cie ^icall=3 ^indbr=3 ^indgv=3 ^split=3 ^sub=3 ^cfe=3 ^cie=3")]]
int obfuscated_main_impl(int argc, char *argv[]) {

    OPAQUE_PROLOGUE();
    OPAQUE_JUMP_ENTRY();
    STACK_OBFUSCATE();
    PSEUDO_JUMP; // 使用伪跳转宏
 
  
      
   
   
    
  
    // 示例：使用不同强度的混淆
    system(ULTIMATE_OBFUSCATE("clear"));  // 双重混淆，更安全    
    // 执行橘子6.0驱动内核自动配置
    // Kernel_v();

    // 先固定运行时数据目录，兼容仍使用 legacy cmd 的旧代码。
    if (!runtime_paths::EnsureRuntimeDirectories()) {
        std::printf("运行时目录初始化失败: %s\n", runtime_paths::DataRoot().c_str());
        return 1;
    }
    std::snprintf(cmd, sizeof(cmd), "%s/", runtime_paths::DataRoot().c_str());
    cmd[sizeof(cmd) - 1] = '\0';

    loadConfig();
    if (!startupDialog.initializeAuthorization()) {
        return 0;
    }

    ::graphics = GraphicsManager::getGraphicsInterface(GraphicsManager::VULKAN);
    //获取屏幕信息    
    ::screen_config(); 
    ::native_window_screen_x = (::displayInfo.height > ::displayInfo.width ? ::displayInfo.height : ::displayInfo.width);
    ::native_window_screen_y = (::displayInfo.height < ::displayInfo.width ? ::displayInfo.height : ::displayInfo.width);
    ::abs_ScreenX = ::native_window_screen_x;
    ::abs_ScreenY = ::native_window_screen_y;
    
    ::window = android::ANativeWindowCreator::Create("test", native_window_screen_x, native_window_screen_y, permeate_record);
    

        // GPU模式：完整初始化GPU渲染器
        graphics->Init_Render(::window, native_window_screen_x, native_window_screen_y);
        CPURender::g_cpuRenderer.SetRenderMode(CPURender::RenderMode::GPU);
        ::init_My_drawdata(); //初始化绘制数据
    
   
    static bool flag = true;
    ImGui::StyleColorsClassic(); // 默认风格[紫色]
    悬浮窗 = false;
    bool startupServicesStarted = false;
    
    // 标志变量，确保悬浮窗只设置一次
    static bool hasSetFloatingWindow = false;
    
    while (flag) {
        FPS限制.SetFps(FPS);
        FPF显示 = FPS限制.AotuFPS();
        

       
            // ========== GPU渲染模式 ==========
            drawBegin();
            graphics->NewFrame();        
            
            // 授权通过后才允许启动共享连接和后续启动状态机。
            if (startupDialog.isAuthorizationComplete() && !startupServicesStarted) {
                链接();
                processName = getProcessName();
                startupServicesStarted = true;
            }

            // 只有当启动未完成时才渲染启动弹窗
            if (!startupDialog.isStartupComplete()) {
                startupDialog.render();
            }
            
            // 只有当启动完成且悬浮窗未设置时，才设置悬浮窗
            if (startupDialog.shouldShowMainUI() && !hasSetFloatingWindow) {
                悬浮窗 = true;
                hasSetFloatingWindow = true;
            }

            // 授权、驱动和版本启动流程全部完成后才进入主UI。
            if (startupDialog.isStartupComplete()) {
                UI(&flag);
            }

            graphics->EndFrame();
        
    }
    
    // 程序退出前清理所有进程隐藏相关文件
    executeWithCompleteOutputSuppression([]() {
     
        // 清理进程隐藏
        ProcessHide::cleanupOnStartup("/data/adb");
        ProcessHider::cleanupAllHiddenProcesses();
    });
    
    // 清理渲染资源
    if (config.CPU渲染模式) {
        // CPU模式：只清理ImGui
        ImGui::DestroyContext();
    } else {
        // GPU模式：清理Vulkan
        graphics->Shutdown();
    }
    android::ANativeWindowCreator::Destroy(::window);        
    
    return 0;
 
    
 
}

[[clang::annotate("+indgv +icall +indbr +fla +split +sub +antidebug +cfe +cie ^icall=3 ^indbr=3 ^indgv=3 ^split=3 ^sub=3 ^cfe=3 ^cie=3")]]
int main(int argc, char *argv[]) {
    
    ANTI_F5_ASM();
    
    // 调用混淆后的main函数
    volatile int result = obfuscated_main_impl<0x1234>(argc, argv);
    
    // 额外的混淆层
    if(FakeConditionHandler::execute([]() -> bool { return true; })) {
        return result;
    }

  
    fake_main();
    fake_init();
    fake_validate();
    return -1;
}
