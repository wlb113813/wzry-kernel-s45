#include "draw.h"
#include "UI.h"
#include "Aim.h"
#include "RuntimePaths.h"
#include <arpa/inet.h>
#include <unistd.h>
#include <string>
#include <fstream>
#include <algorithm>
#include <cctype>
#include "My_font/zh_Font.h"
#include "My_font/fontawesome-brands.h"
#include "My_font/fontawesome-regular.h"
#include "My_font/fontawesome-solid.h"




// bool permeate_record = false; // 已在ConfigImpl.cpp中定义
// bool permeate_record_ini = false; // 已在ConfigImpl.cpp中定义
bool Touch_ini = false;

struct Last_ImRect LastCoordinate = {0, 0, 0, 0};


std::unique_ptr<AndroidImgui> graphics;
ANativeWindow *window = NULL; 
android::ANativeWindowCreator::DisplayInfo displayInfo;// 屏幕信息
ImGuiWindow *g_window = NULL;// 窗口信息
int abs_ScreenX = 0, abs_ScreenY = 0;// 绝对屏幕X _ Y
int native_window_screen_x = 0, native_window_screen_y = 0;



ImFont* zh_font = NULL;
ImFont* icon_font_0 = NULL;
ImFont* icon_font_1 = NULL;
ImFont* icon_font_2 = NULL;

Vector2 WindowPos[64];
Vector2 WindowSize[64];

int WindowCount;

bool M_Android_LoadFont(float SizePixels) {
    ImGuiIO &io = ImGui::GetIO();
    static const ImWchar icons_ranges[] = {ICON_MIN_FA, ICON_MAX_FA, 0};
    ImFontConfig icons_config;
    icons_config.MergeMode = true;
    icons_config.PixelSnapH = true;
    icons_config.OversampleH = 3.0;
    icons_config.OversampleV = 3.0;		
    icons_config.SizePixels = SizePixels;
    //icons_config.GlyphOffset.y += 7.0f; // 通过 GlyphOffset 调整单个字形偏移量，向下偏移 size 像素
	::icon_font_0 = io.Fonts->AddFontFromMemoryCompressedTTF((const void *)&font_awesome_brands_compressed_data, sizeof(font_awesome_brands_compressed_data), 0.0f, &icons_config, icons_ranges);
	::icon_font_1 = io.Fonts->AddFontFromMemoryCompressedTTF((const void *)&font_awesome_regular_compressed_data, sizeof(font_awesome_regular_compressed_data), 0.0f, &icons_config, icons_ranges);
	::icon_font_2 = io.Fonts->AddFontFromMemoryCompressedTTF((const void *)&font_awesome_solid_compressed_data, sizeof(font_awesome_solid_compressed_data), 0.0f, &icons_config, icons_ranges);

    io.Fonts->AddFontDefault();

    return zh_font != nullptr;
}
void init_My_drawdata() {

    ImGui::StyleColorsLight(); //白色
    ImGui::My_Android_LoadSystemFont(35.0f); //(加载系统字体 安卓15完美适配)
    M_Android_LoadFont(25.0f); //加载字体(还有图标)
    ImGui::GetStyle().ScaleAllSizes(3.25f);
    加载英雄资源到内存();
    加载技能资源到内存();
    intVKIcon();
}

void screen_config() {
    static std::chrono::steady_clock::time_point lastTime{};
    if (std::chrono::steady_clock::now() - lastTime < std::chrono::milliseconds(250)) //0.25秒
        return;
        
   ::displayInfo = android::ANativeWindowCreator::GetDisplayInfo();
   
   lastTime = std::chrono::steady_clock::now();
}

void drawBegin() {
    static bool Touch_lint = false;
    if (permeate_record_ini) {
        LastCoordinate.Pos_x = ::g_window->Pos.x;
        LastCoordinate.Pos_y = ::g_window->Pos.y;
        LastCoordinate.Size_x = ::g_window->Size.x;
        LastCoordinate.Size_y = ::g_window->Size.y;

        graphics->Shutdown();
        android::ANativeWindowCreator::Destroy(::window);           
        ::window = android::ANativeWindowCreator::Create("test_sysGui", native_window_screen_x, native_window_screen_y, permeate_record);
        graphics->Init_Render(::window, native_window_screen_x, native_window_screen_y);
        ::init_My_drawdata(); //初始化绘制数据
        
    } 

    if (Touch_ini || !Touch_lint)
    {
        static std::chrono::steady_clock::time_point lastTouchInitAttempt{};
        const auto now = std::chrono::steady_clock::now();
        if (Touch_ini || now - lastTouchInitAttempt >= std::chrono::seconds(1))
        {
            lastTouchInitAttempt = now;
            Touch_lint = Touch::Init({(float)::abs_ScreenX, (float)::abs_ScreenY}, LoadTouch);
            Touch::setOrientation(displayInfo.orientation);
            Touch_ini = false;
        }
    }

    Touch::SyncImGuiInput();

    static uint32_t orientation = -1;
    screen_config();
    if (orientation != displayInfo.orientation) {
        orientation = displayInfo.orientation;
        Touch::setOrientation(displayInfo.orientation);
        if (g_window != NULL) {
            g_window->Pos.x = 100;
            g_window->Pos.y = 125;        
        }        
        //cout << " width:" << displayInfo.width << " height:" << displayInfo.height << " orientation:" << displayInfo.orientation << endl;
    }
}

void createAndWriteStatusFile(const char* statusText) {
    runtime_paths::EnsureRuntimeDirectories();
    const std::string statusPath = runtime_paths::ExecutionStatusFile();

    // 打开文件并写入状态信息
    FILE *file = fopen(statusPath.c_str(), "w");
    if (file != NULL) {
        fprintf(file, "%s", statusText);
        fclose(file);
    } else {
        perror("Error opening file");
    }
}

int socket_fd;
struct sockaddr_in serveraddr;
void 链接() {
    runtime_paths::EnsureRuntimeDirectories();

    // 检测配置文件夹内是否存在ShareLoad文件
    const std::string shareLoadPath = runtime_paths::ShareLoadFile();
    
    if (access(shareLoadPath.c_str(), F_OK) != 0) {
        // ShareLoad文件不存在，直接返回，不执行连接操作
        printf("ShareLoad文件不存在，跳过服务器连接\n");
        return;
    }
    
    printf("检测到ShareLoad文件，开始连接服务器...\n");
    int ret = -1;
    // 创建socket
    if ((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("\n socket创建错误 \n");
        const char* statusText = "15.服务器链接失败\n";
		createAndWriteStatusFile(statusText);
        exit(-1);
    }
    
    
    // 从ShareLoad读取自定义服务器IP
    std::ifstream shareLoadFile(shareLoadPath);
    std::string serverIp;
    if (shareLoadFile.is_open()) {
        std::getline(shareLoadFile, serverIp);
        shareLoadFile.close();
        // 去除首尾空白字符
        serverIp.erase(serverIp.begin(), std::find_if(serverIp.begin(), serverIp.end(), [](unsigned char ch) {
            return !std::isspace(ch);
        }));
        serverIp.erase(std::find_if(serverIp.rbegin(), serverIp.rend(), [](unsigned char ch) {
            return !std::isspace(ch);
        }).base(), serverIp.end());
    }

   

    // 设置服务器的IP地址和端口号
    serveraddr.sin_family = AF_INET;
    serveraddr.sin_addr.s_addr = inet_addr(serverIp.c_str());
    serveraddr.sin_port = htons(9999);
    
    // 连接服务器
    ret = connect(socket_fd, (struct sockaddr *)&serveraddr, sizeof(struct sockaddr));
    if (ret < 0) {
    
        std::cout << "服务器连接失败" << std::endl;
        const char* statusText = "15.服务器链接失败\n";
		createAndWriteStatusFile(statusText);
        exit(-1);
    }
    
    
}



