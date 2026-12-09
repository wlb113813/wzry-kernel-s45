#include "CPURender/CPUUI.h"
#include "../Android_draw/Confing.h"
#include <cstdio>

// 外部变量声明
extern int FPS;
extern int abs_ScreenX;
extern int abs_ScreenY;
extern int Gamenotstart;
extern bool LoadTouch;
extern bool permeate_record;
extern int Drivermodel;
extern string processName;
extern string Summoner;
extern void saveConfig();
extern void DrawInit();

// 声明获取游戏版本的函数（在DrawGame.h中定义）
extern char* GetVersion();

// 声明全局悬浮窗变量（在UI.h中定义）
extern bool 悬浮窗;
extern bool 用户悬浮窗;

namespace CPURender {

// ========== CPUUIManager实现 ==========
CPUUIManager* CPUUIManager::instance = nullptr;

CPUUIManager::CPUUIManager()
    : mainWindow(nullptr)
    , userWindow(nullptr)
    , showMainWindow(true)
    , showUserWindow(false)
    , windowCanMove(false)
    , lockedPos(0, 0)
    , selectedRoom(0)
    , selectedFunction(0)
    , selectedUserRoom(0)
    , lastTouchPos(0, 0)
    , lastTouchDown(false)
    , isDraggingWindow(false)
    , isPressingButton(false)
    , pressedButtonId(-1)
    , dragOffset(0, 0)
{
}

CPUUIManager::~CPUUIManager() {
    widgets.clear();
}

CPUUIManager* CPUUIManager::GetInstance() {
    if (!instance) {
        instance = new CPUUIManager();
    }
    return instance;
}

void CPUUIManager::Initialize() {
    // 根据配置设置渲染模式
    if (config.CPU渲染模式) {
        CPURender::g_cpuRenderer.SetRenderMode(CPURender::RenderMode::CPU);
    } else {
        CPURender::g_cpuRenderer.SetRenderMode(CPURender::RenderMode::GPU);
    }
    
    // 创建主窗口
    mainWindow = std::make_unique<CPUWindow>("SmartHomeControl");
    mainWindow->SetSize(ImVec2(1620, 950));
    mainWindow->SetBgAlpha(0.95f);
    mainWindow->SetDraggable(windowCanMove);
    
    // 计算居中位置
    ImVec2 centerPos = ImVec2(
        (abs_ScreenX - 1620) * 0.5f,
        (abs_ScreenY - 950) * 0.5f
    );
    mainWindow->SetPos(centerPos);
    lockedPos = centerPos;
    
    // 创建用户窗口
    userWindow = std::make_unique<CPUWindow>("UserControl");
    userWindow->SetSize(ImVec2(1500, 900));
    userWindow->SetBgAlpha(0.95f);
    userWindow->SetDraggable(false);
    
    // 用户窗口居中位置
    ImVec2 userCenterPos = ImVec2(
        (abs_ScreenX - 1500) * 0.5f,
        (abs_ScreenY - 900) * 0.5f
    );
    userWindow->SetPos(userCenterPos);
    
    // 暂时不构建UI，避免访问未初始化的资源
    // BuildMainWindowUI();
    // BuildUserWindowUI();
}

void CPUUIManager::Render(CPUDrawList* drawList) {
    if (!drawList) return;
    
    // 同步悬浮窗状态
    showMainWindow = ::悬浮窗;
    showUserWindow = ::用户悬浮窗;
    
    // 渲染主窗口
    if (showMainWindow && mainWindow) {
        RenderMainWindow(drawList);
    }
    
    // 渲染用户窗口
    if (showUserWindow && userWindow) {
        RenderUserWindow(drawList);
    }
    
    // 渲染移动锁定按钮
    if (showMainWindow) {
        DrawMoveLockButton(drawList);
    }
}

void CPUUIManager::HandleTouch(const ImVec2& touchPos, bool isDown) {
    if (!isDown && lastTouchDown) {
        // 触摸抬起，重置所有交互状态
        isDraggingWindow = false;
        isPressingButton = false;
        pressedButtonId = -1;
        
        if (showMainWindow && mainWindow) {
            mainWindow->HandleTouch(touchPos, false);
        }
        if (showUserWindow && userWindow) {
            userWindow->HandleTouch(touchPos, false);
        }
        
        lastTouchDown = false;
        return;
    }
    
    if (isDown && !lastTouchDown) {
        // 新的触摸按下，检测按钮点击
        lastTouchPos = touchPos;
        lastTouchDown = true;
        
        // 检测主窗口按钮
        if (showMainWindow && mainWindow) {
            ImVec2 windowPos = mainWindow->GetPos();
            ImVec2 windowSize = mainWindow->GetSize();
            
            // 检测退出按钮
            ImVec2 exitButtonPos = ImVec2(windowPos.x + windowSize.x - 100, windowPos.y + 20);
            if (touchPos.x >= exitButtonPos.x && touchPos.x <= exitButtonPos.x + 60 &&
                touchPos.y >= exitButtonPos.y && touchPos.y <= exitButtonPos.y + 60) {
                ::悬浮窗 = false;
                showMainWindow = false;
                return;
            }
            
            // 检测Home按钮
            ImVec2 homeButtonPos = ImVec2(windowPos.x + 20, windowPos.y + 20);
            if (touchPos.x >= homeButtonPos.x && touchPos.x <= homeButtonPos.x + 60 &&
                touchPos.y >= homeButtonPos.y && touchPos.y <= homeButtonPos.y + 60) {
                selectedRoom = 0;
                return;
            }
            
            // 检测标签页
            const bool hasDriverSettingsPage =
                config.版本控制 == 0 && (Drivermodel == 5 || Drivermodel == 6);
            const int roomCount = hasDriverSettingsPage ? 8 : 5;
            if (!hasDriverSettingsPage && selectedRoom == 7) {
                selectedRoom = 0;
            }
            for (int i = 0; i < roomCount; ++i) {
                ImVec2 tabPos = ImVec2(windowPos.x + 100 + i * 150, windowPos.y + 20);
                if (touchPos.x >= tabPos.x && touchPos.x <= tabPos.x + 140 &&
                    touchPos.y >= tabPos.y && touchPos.y <= tabPos.y + 60) {
                    selectedRoom = i;
                    return;
                }
            }
            
            // 检测移动锁定按钮
            ImVec2 lockButtonPos = ImVec2(windowPos.x + windowSize.x - 80, windowPos.y + windowSize.y - 80);
            if (touchPos.x >= lockButtonPos.x && touchPos.x <= lockButtonPos.x + 60 &&
                touchPos.y >= lockButtonPos.y && touchPos.y <= lockButtonPos.y + 60) {
                windowCanMove = !windowCanMove;
                mainWindow->SetDraggable(windowCanMove);
                return;
            }
            
            // 检测标题栏（开始拖动）
            if (windowCanMove) {
                ImVec2 titleBarEnd = ImVec2(windowPos.x + windowSize.x, windowPos.y + 80);
                if (touchPos.x >= windowPos.x && touchPos.x <= titleBarEnd.x &&
                    touchPos.y >= windowPos.y && touchPos.y <= titleBarEnd.y) {
                    // 开始拖动窗口
                    isDraggingWindow = true;
                    dragOffset = ImVec2(touchPos.x - windowPos.x, touchPos.y - windowPos.y);
                    return;
                }
            }
        }
        
        // 检测用户窗口按钮
        if (showUserWindow && userWindow) {
            ImVec2 windowPos = userWindow->GetPos();
            
            // 返回按钮
            ImVec2 backButtonPos = ImVec2(windowPos.x + 20, windowPos.y + 20);
            if (touchPos.x >= backButtonPos.x && touchPos.x <= backButtonPos.x + 60 &&
                touchPos.y >= backButtonPos.y && touchPos.y <= backButtonPos.y + 60) {
                ::用户悬浮窗 = false;
                showUserWindow = false;
                ::悬浮窗 = true;
                showMainWindow = true;
                return;
            }
            
            // 用户窗口标签页
            for (int i = 0; i < 4; ++i) {
                ImVec2 tabPos = ImVec2(windowPos.x + 100 + i * 150, windowPos.y + 20);
                if (touchPos.x >= tabPos.x && touchPos.x <= tabPos.x + 140 &&
                    touchPos.y >= tabPos.y && touchPos.y <= tabPos.y + 60) {
                    selectedUserRoom = i;
                    return;
                }
            }
        }
    }
    
    // 处理拖动
    if (isDraggingWindow && isDown && showMainWindow && mainWindow) {
        ImVec2 newPos = ImVec2(touchPos.x - dragOffset.x, touchPos.y - dragOffset.y);
        mainWindow->SetPos(newPos);
        lastTouchPos = touchPos;
    }
    
    lastTouchPos = touchPos;
}

void CPUUIManager::ToggleWindow() {
    showMainWindow = !showMainWindow;
    showUserWindow = !showUserWindow;
}

void CPUUIManager::SetWindowMoveLock(bool locked) {
    windowCanMove = !locked;
    if (mainWindow) {
        mainWindow->SetDraggable(windowCanMove);
    }
}

void CPUUIManager::BuildMainWindowUI() {
    // 构建主窗口的UI组件
    // 这里可以预先创建一些静态组件
}

void CPUUIManager::BuildUserWindowUI() {
    // 构建用户窗口的UI组件
}

void CPUUIManager::RenderMainWindow(CPUDrawList* drawList) {
    if (!mainWindow || !drawList) {
        // 如果窗口未初始化，显示错误信息
        if (drawList) {
            drawList->AddText(ImVec2(100, 100), IM_COL32(255, 0, 0, 255), 
                            "[CPU Render] Main Window Not Initialized");
        }
        return;
    }
    
    // 绘制主窗口背景和边框
    mainWindow->DrawWindow(drawList);
    
    ImVec2 windowPos = mainWindow->GetPos();
    ImVec2 windowSize = mainWindow->GetSize();
    
    // 绘制顶部栏（Logo + 标签页 + 控制按钮）
    ImVec2 topBarPos = ImVec2(windowPos.x + 20, windowPos.y + 20);
    
    // 绘制Home图标按钮
    ImVec2 homeButtonPos = topBarPos;
    ImVec2 homeButtonSize = ImVec2(60, 60);
    drawList->AddRectFilled(homeButtonPos, 
                           ImVec2(homeButtonPos.x + homeButtonSize.x, homeButtonPos.y + homeButtonSize.y),
                           IM_COL32(60, 60, 65, 255), 8.0f);
    drawList->AddText(ImVec2(homeButtonPos.x + 18, homeButtonPos.y + 18), 
                     IM_COL32_WHITE, "H");
    
    // 绘制房间标签页
    DrawRoomTabs(drawList, ImVec2(topBarPos.x + 80, topBarPos.y));
    
    // 绘制右上角控制按钮
    ImVec2 controlButtonPos = ImVec2(windowPos.x + windowSize.x - 100, topBarPos.y);
    
    // Tell文本
    drawList->AddText(ImVec2(controlButtonPos.x - 200, controlButtonPos.y + 20),
                     IM_COL32(255, 191, 204, 255), "Tell [CPU]");
    
    // 退出按钮
    drawList->AddRectFilled(controlButtonPos,
                           ImVec2(controlButtonPos.x + 60, controlButtonPos.y + 60),
                           IM_COL32(200, 60, 60, 255), 8.0f);
    drawList->AddText(ImVec2(controlButtonPos.x + 18, controlButtonPos.y + 18),
                     IM_COL32_WHITE, "X");
    
    // 绘制分隔线
    ImVec2 separatorY = ImVec2(windowPos.x + 20, topBarPos.y + 80);
    drawList->AddLine(separatorY, 
                     ImVec2(separatorY.x + windowSize.x - 40, separatorY.y),
                     IM_COL32(100, 100, 100, 150), 2.0f);
    
    // 渲染页面内容
    ImVec2 contentPos = ImVec2(windowPos.x + 30, separatorY.y + 20);
    ImVec2 contentSize = ImVec2(windowSize.x - 60, windowSize.y - (separatorY.y - windowPos.y) - 40);
    
    // 根据选择的房间渲染不同页面
    switch (selectedRoom) {
        case 0: RenderHomePage(drawList); break;
        case 1: RenderBasicFunctionPage(drawList); break;
        case 2: RenderParamConfigPage(drawList); break;
        case 3: RenderColorSettingsPage(drawList); break;
        case 4: RenderTouchFunctionPage(drawList); break;
        case 5: RenderAimPage(drawList); break;
        case 6: RenderScriptPage(drawList); break;
        case 7: RenderKPMSettingsPage(drawList); break;
        default: break;
    }
}

void CPUUIManager::RenderUserWindow(CPUDrawList* drawList) {
    if (!userWindow || !drawList) return;
    
    // 绘制用户窗口背景和边框
    userWindow->DrawWindow(drawList);
    
    ImVec2 windowPos = userWindow->GetPos();
    ImVec2 windowSize = userWindow->GetSize();
    
    // 绘制顶部栏
    ImVec2 topBarPos = ImVec2(windowPos.x + 20, windowPos.y + 20);
    
    // 返回按钮
    ImVec2 backButtonPos = topBarPos;
    ImVec2 backButtonSize = ImVec2(60, 60);
    drawList->AddRectFilled(backButtonPos,
                           ImVec2(backButtonPos.x + backButtonSize.x, backButtonPos.y + backButtonSize.y),
                           IM_COL32(60, 60, 65, 255), 8.0f);
    drawList->AddText(ImVec2(backButtonPos.x + 18, backButtonPos.y + 18),
                     IM_COL32_WHITE, "<");
    
    // 绘制用户标签页
    DrawUserTabs(drawList, ImVec2(topBarPos.x + 80, topBarPos.y));
    
    // 根据选择的页面渲染内容
    switch (selectedUserRoom) {
        case 0: RenderUserInfoPage(drawList); break;
        case 1: RenderSettingsPage(drawList); break;
        case 2: RenderColorCustomPage(drawList); break;
        default: break;
    }
}

// ========== 页面渲染实现 ==========
void CPUUIManager::RenderHomePage(CPUDrawList* drawList) {
    if (!mainWindow || !drawList) return;
    
    ImVec2 windowPos = mainWindow->GetPos();
    ImVec2 contentPos = ImVec2(windowPos.x + 30, windowPos.y + 120);
    
    // 绘制状态信息
    drawList->AddText(contentPos, IM_COL32_WHITE, "主页 - CPU渲染模式");
    
    // 游戏状态
    ImVec2 statusPos = ImVec2(contentPos.x, contentPos.y + 40);
    if (Gamenotstart == 0) {
        drawList->AddText(statusPos, IM_COL32(76, 178, 102, 255), "游戏状态: 已连接");
        
        // 显示游戏版本
        char* gameVersion = GetVersion();
        if (gameVersion != nullptr) {
            char versionText[128];
            const char* serverType = (strcmp(gameVersion, "10.4.1.6") == 0) ? "正式" : "抢先";
            snprintf(versionText, sizeof(versionText), "Game Version: %s [%s服]", gameVersion, serverType);
            drawList->AddText(ImVec2(statusPos.x, statusPos.y + 30), 
                             IM_COL32(76, 178, 102, 255), versionText);
        }
    } else {
        drawList->AddText(statusPos, IM_COL32(255, 51, 51, 255), "游戏状态: 未连接");
    }
    
    // FPS设置
    ImVec2 fpsPos = ImVec2(contentPos.x, statusPos.y + 80);
    char fpsText[64];
    snprintf(fpsText, sizeof(fpsText), "刷新帧率: %d FPS", FPS);
    drawList->AddText(fpsPos, IM_COL32_WHITE, fpsText);
    
    // 驱动状态
    ImVec2 driverPos = ImVec2(contentPos.x, fpsPos.y + 40);
    const char* driverNames[] = {"Dev", "Proc", "Hook", "DitPro", "Pure C", "KPM", "Orange 6.0", "TwT", "Paradise", "Kma HW", "Kma Kernel", "Kma NoCache", "DitPro KPM", "DitPro KO", "LinYu", "LinYu Safe", "LinYu Fast", "Paradise", "TwT"};
    char driverText[128];
    snprintf(driverText, sizeof(driverText), "驱动类型: %s", 
             (Drivermodel >= 0 && Drivermodel < (int)(sizeof(driverNames) / sizeof(driverNames[0]))) ? driverNames[Drivermodel] : "未知");
    drawList->AddText(driverPos, IM_COL32(153, 204, 255, 255), driverText);
    
    // 触摸驱动状态
    ImVec2 touchPos = ImVec2(contentPos.x, driverPos.y + 30);
    const char* touchStatus = LoadTouch ? "已加载" : "未加载";
    ImU32 touchColor = LoadTouch ? IM_COL32(76, 178, 102, 255) : IM_COL32(255, 51, 51, 255);
    char touchText[64];
    snprintf(touchText, sizeof(touchText), "触摸驱动: %s", touchStatus);
    drawList->AddText(touchPos, touchColor, touchText);
    
    // 过录屏状态
    ImVec2 recordPos = ImVec2(contentPos.x, touchPos.y + 30);
    const char* recordStatus = permeate_record ? "已启用" : "未启用";
    ImU32 recordColor = permeate_record ? IM_COL32(76, 178, 102, 255) : IM_COL32(255, 153, 51, 255);
    char recordText[64];
    snprintf(recordText, sizeof(recordText), "过录屏: %s", recordStatus);
    drawList->AddText(recordPos, recordColor, recordText);
    
    // 初始化按钮
    ImVec2 initButtonPos = ImVec2(contentPos.x + 800, contentPos.y + 50);
    ImVec2 initButtonSize = ImVec2(300, 60);
    ImU32 initButtonColor = (Gamenotstart == 0) ? IM_COL32(76, 178, 102, 200) : IM_COL32(204, 51, 51, 200);
    drawList->AddRectFilled(initButtonPos,
                           ImVec2(initButtonPos.x + initButtonSize.x, initButtonPos.y + initButtonSize.y),
                           initButtonColor, 8.0f);
    drawList->AddRect(initButtonPos,
                     ImVec2(initButtonPos.x + initButtonSize.x, initButtonPos.y + initButtonSize.y),
                     IM_COL32(150, 150, 150, 255), 8.0f, 0, 2.0f);
    
    const char* initButtonText = (Gamenotstart == 0) ? "初始成功" : "初始绘制";
    drawList->AddText(ImVec2(initButtonPos.x + 100, initButtonPos.y + 20),
                     IM_COL32_WHITE, initButtonText);
    
    // 提示信息
    ImVec2 tipPos = ImVec2(contentPos.x, contentPos.y + 400);
    drawList->AddText(tipPos, IM_COL32(153, 153, 153, 255), 
                     "当前使用CPU渲染模式，兼容性更强，无需GPU支持");
    drawList->AddText(ImVec2(tipPos.x, tipPos.y + 30), IM_COL32(153, 153, 153, 255),
                     "CPU渲染适用于所有设备，但性能可能略低于GPU模式");
}

void CPUUIManager::RenderBasicFunctionPage(CPUDrawList* drawList) {
    if (!mainWindow || !drawList) return;
    
    ImVec2 windowPos = mainWindow->GetPos();
    ImVec2 contentPos = ImVec2(windowPos.x + 30, windowPos.y + 120);
    
    drawList->AddText(contentPos, IM_COL32_WHITE, "基础功能面板");
    
    // 绘制功能复选框列表
    ImVec2 checkboxPos = ImVec2(contentPos.x, contentPos.y + 50);
    float checkboxSpacing = 40.0f;
    
    const char* functionNames[] = {
        "血量", "方框", "射线", "实体", "回城", "技能", "面板", "兵线", "野怪"
    };
    
    for (int i = 0; i < 9; ++i) {
        int row = i / 3;
        int col = i % 3;
        
        ImVec2 pos = ImVec2(checkboxPos.x + col * 250, checkboxPos.y + row * checkboxSpacing);
        
        // 绘制复选框背景
        float boxSize = 20.0f;
        drawList->AddRectFilled(pos, ImVec2(pos.x + boxSize, pos.y + boxSize),
                               IM_COL32(60, 60, 65, 255), 4.0f);
        drawList->AddRect(pos, ImVec2(pos.x + boxSize, pos.y + boxSize),
                         IM_COL32(120, 120, 120, 200), 4.0f, 0, 1.5f);
        
        // 绘制标签
        drawList->AddText(ImVec2(pos.x + boxSize + 10, pos.y),
                         IM_COL32_WHITE, functionNames[i]);
    }
}

void CPUUIManager::RenderParamConfigPage(CPUDrawList* drawList) {
    if (!mainWindow || !drawList) return;
    
    ImVec2 windowPos = mainWindow->GetPos();
    ImVec2 contentPos = ImVec2(windowPos.x + 30, windowPos.y + 120);
    
    drawList->AddText(contentPos, IM_COL32_WHITE, "参数配置");
    drawList->AddText(ImVec2(contentPos.x, contentPos.y + 40), 
                     IM_COL32(153, 153, 153, 255),
                     "参数配置页面（待完善）");
}

void CPUUIManager::RenderColorSettingsPage(CPUDrawList* drawList) {
    if (!mainWindow || !drawList) return;
    
    ImVec2 windowPos = mainWindow->GetPos();
    ImVec2 contentPos = ImVec2(windowPos.x + 30, windowPos.y + 120);
    
    drawList->AddText(contentPos, IM_COL32_WHITE, "颜色设置");
    drawList->AddText(ImVec2(contentPos.x, contentPos.y + 40),
                     IM_COL32(153, 153, 153, 255),
                     "颜色设置页面（待完善）");
}

void CPUUIManager::RenderTouchFunctionPage(CPUDrawList* drawList) {
    if (!mainWindow || !drawList) return;
    
    ImVec2 windowPos = mainWindow->GetPos();
    ImVec2 contentPos = ImVec2(windowPos.x + 30, windowPos.y + 120);
    
    drawList->AddText(contentPos, IM_COL32_WHITE, "触摸功能");
    drawList->AddText(ImVec2(contentPos.x, contentPos.y + 40),
                     IM_COL32(153, 153, 153, 255),
                     "触摸功能页面（待完善）");
}

void CPUUIManager::RenderAimPage(CPUDrawList* drawList) {
    if (!mainWindow || !drawList) return;
    
    ImVec2 windowPos = mainWindow->GetPos();
    ImVec2 contentPos = ImVec2(windowPos.x + 30, windowPos.y + 120);
    
    drawList->AddText(contentPos, IM_COL32_WHITE, "自瞄功能");
    
    // 显示召唤师名称
    if (!Summoner.empty()) {
        char summonerText[128];
        snprintf(summonerText, sizeof(summonerText), "召唤师: %s", Summoner.c_str());
        drawList->AddText(ImVec2(contentPos.x, contentPos.y + 40),
                         IM_COL32(255, 215, 0, 255), summonerText);
    }
    
    drawList->AddText(ImVec2(contentPos.x, contentPos.y + 80),
                     IM_COL32(153, 153, 153, 255),
                     "自瞄功能页面（待完善）");
}

void CPUUIManager::RenderScriptPage(CPUDrawList* drawList) {
    if (!mainWindow || !drawList) return;
    
    ImVec2 windowPos = mainWindow->GetPos();
    ImVec2 contentPos = ImVec2(windowPos.x + 30, windowPos.y + 120);
    
    drawList->AddText(contentPos, IM_COL32_WHITE, "换装脚本");
    drawList->AddText(ImVec2(contentPos.x, contentPos.y + 40),
                     IM_COL32(153, 153, 153, 255),
                     "换装脚本页面（待完善）");
}

void CPUUIManager::RenderKPMSettingsPage(CPUDrawList* drawList) {
    if (!mainWindow || !drawList) return;
    
    ImVec2 windowPos = mainWindow->GetPos();
    ImVec2 contentPos = ImVec2(windowPos.x + 30, windowPos.y + 120);
    
    if (Drivermodel == 5) {
        drawList->AddText(contentPos, IM_COL32(76, 178, 76, 255), "KPM驱动设置");
        drawList->AddText(ImVec2(contentPos.x, contentPos.y + 40),
                         IM_COL32(153, 153, 153, 255),
                         "CPU亲和、读取模式等参数沿用主配置");
    } else if (Drivermodel == 6) {
        drawList->AddText(contentPos, IM_COL32(76, 178, 76, 255), "橘子6.0驱动设置");
        drawList->AddText(ImVec2(contentPos.x, contentPos.y + 40),
                         IM_COL32(153, 153, 153, 255),
                         "橘子驱动内核配置入口");
    } else {
        drawList->AddText(contentPos, IM_COL32(153, 153, 153, 255), "当前驱动没有专用设置");
    }
}

// ========== 用户窗口页面渲染 ==========
void CPUUIManager::RenderUserInfoPage(CPUDrawList* drawList) {
    if (!userWindow || !drawList) return;
    
    ImVec2 windowPos = userWindow->GetPos();
    ImVec2 contentPos = ImVec2(windowPos.x + 30, windowPos.y + 120);
    
    drawList->AddText(contentPos, IM_COL32(102, 204, 102, 255), "用户信息");

    // 召唤师名称
    if (!Summoner.empty()) {
        ImVec2 summonerPos = ImVec2(contentPos.x, contentPos.y + 50);
        char summonerText[128];
        snprintf(summonerText, sizeof(summonerText), "召唤师: %s", Summoner.c_str());
        drawList->AddText(summonerPos, IM_COL32(255, 204, 102, 255), summonerText);
    }
}

void CPUUIManager::RenderSettingsPage(CPUDrawList* drawList) {
    if (!userWindow || !drawList) return;
    
    ImVec2 windowPos = userWindow->GetPos();
    ImVec2 contentPos = ImVec2(windowPos.x + 30, windowPos.y + 120);
    
    drawList->AddText(contentPos, IM_COL32_WHITE, "渲染设置");
    
    // 渲染模式选择
    ImVec2 modePos = ImVec2(contentPos.x, contentPos.y + 50);
    
    // 标题
    drawList->AddText(modePos, IM_COL32(255, 204, 102, 255), "渲染模式:");
    
    // 当前模式显示
    ImVec2 currentModePos = ImVec2(modePos.x, modePos.y + 30);
    const char* currentMode = config.CPU渲染模式 ? "CPU渲染模式" : "GPU渲染模式";
    ImU32 modeColor = config.CPU渲染模式 ? IM_COL32(102, 204, 255, 255) : IM_COL32(102, 255, 102, 255);
    drawList->AddText(currentModePos, modeColor, currentMode);
    
    // 切换按钮
    ImVec2 toggleButtonPos = ImVec2(modePos.x, currentModePos.y + 40);
    ImVec2 toggleButtonSize = ImVec2(200, 50);
    
    // 检查按钮点击
    static bool lastTouchState = false;
    if (lastTouchDown && !lastTouchState) {
        // 检查是否点击了切换按钮
        if (lastTouchPos.x >= toggleButtonPos.x && 
            lastTouchPos.x <= toggleButtonPos.x + toggleButtonSize.x &&
            lastTouchPos.y >= toggleButtonPos.y && 
            lastTouchPos.y <= toggleButtonPos.y + toggleButtonSize.y) {
            
            ToggleRenderMode();
        }
    }
    lastTouchState = lastTouchDown;
    
    // 绘制切换按钮
    drawList->AddRectFilled(toggleButtonPos,
                           ImVec2(toggleButtonPos.x + toggleButtonSize.x, 
                                  toggleButtonPos.y + toggleButtonSize.y),
                           IM_COL32(60, 120, 180, 255), 8.0f);
    drawList->AddRect(toggleButtonPos,
                     ImVec2(toggleButtonPos.x + toggleButtonSize.x, 
                            toggleButtonPos.y + toggleButtonSize.y),
                     IM_COL32(120, 120, 120, 200), 8.0f, 0, 2.0f);
    
    const char* buttonText = "切换渲染模式";
    drawList->AddText(ImVec2(toggleButtonPos.x + 40, toggleButtonPos.y + 15),
                     IM_COL32_WHITE, buttonText);
    
    // 说明文本
    ImVec2 descPos = ImVec2(modePos.x, toggleButtonPos.y + 70);
    drawList->AddText(descPos, IM_COL32(178, 178, 178, 255), 
                     "CPU模式: 兼容性强，无需GPU支持");
    drawList->AddText(ImVec2(descPos.x, descPos.y + 25), IM_COL32(178, 178, 178, 255),
                     "GPU模式: 性能更好，需要Vulkan支持");
    drawList->AddText(ImVec2(descPos.x, descPos.y + 50), IM_COL32(255, 153, 51, 255),
                     "注意: 切换后会立即生效");
}

void CPUUIManager::RenderColorCustomPage(CPUDrawList* drawList) {
    if (!userWindow || !drawList) return;
    
    ImVec2 windowPos = userWindow->GetPos();
    ImVec2 contentPos = ImVec2(windowPos.x + 30, windowPos.y + 120);
    
    drawList->AddText(contentPos, IM_COL32(51, 153, 255, 255), "配色工坊");
    drawList->AddText(ImVec2(contentPos.x, contentPos.y + 40),
                     IM_COL32(153, 153, 153, 255),
                     "专业颜色自定义页面（待完善）");
}


// ========== 辅助函数实现 ==========
void CPUUIManager::DrawRoomTabs(CPUDrawList* drawList, const ImVec2& pos) {
    const char* roomNames[] = {
        "主页", "基础", "参数", "颜色", "触摸", "自瞄", "换装",
        (Drivermodel == 6) ? "橘子" : "KPM"
    };
    
    const bool hasDriverSettingsPage =
        config.版本控制 == 0 && (Drivermodel == 5 || Drivermodel == 6);
    const int roomCount = hasDriverSettingsPage ? 8 : 5;
    if (!hasDriverSettingsPage && selectedRoom == 7) {
        selectedRoom = 0;
    }
    float tabWidth = 120.0f;
    float tabHeight = 50.0f;
    
    for (int i = 0; i < roomCount; ++i) {
        ImVec2 tabPos = ImVec2(pos.x + i * (tabWidth + 10), pos.y);
        
        ImU32 tabColor = (selectedRoom == i) ?
                        IM_COL32(70, 140, 220, 255) : IM_COL32(50, 50, 55, 255);
        
        drawList->AddRectFilled(tabPos,
                               ImVec2(tabPos.x + tabWidth, tabPos.y + tabHeight),
                               tabColor, 8.0f);
        drawList->AddRect(tabPos,
                         ImVec2(tabPos.x + tabWidth, tabPos.y + tabHeight),
                         IM_COL32(100, 100, 100, 150), 8.0f, 0, 1.0f);
        
        drawList->AddText(ImVec2(tabPos.x + tabWidth * 0.5f - 20, tabPos.y + 15),
                         IM_COL32_WHITE, roomNames[i]);
    }
}

void CPUUIManager::DrawUserTabs(CPUDrawList* drawList, const ImVec2& pos) {
    const char* tabNames[] = {"用户", "设置", "配色"};

    float tabWidth = 120.0f;
    float tabHeight = 50.0f;

    for (int i = 0; i < 3; ++i) {
        ImVec2 tabPos = ImVec2(pos.x + i * (tabWidth + 10), pos.y);
        
        ImU32 tabColor = (selectedUserRoom == i) ?
                        IM_COL32(70, 140, 220, 255) : IM_COL32(50, 50, 55, 255);
        
        drawList->AddRectFilled(tabPos,
                               ImVec2(tabPos.x + tabWidth, tabPos.y + tabHeight),
                               tabColor, 8.0f);
        drawList->AddRect(tabPos,
                         ImVec2(tabPos.x + tabWidth, tabPos.y + tabHeight),
                         IM_COL32(100, 100, 100, 150), 8.0f, 0, 1.0f);
        
        drawList->AddText(ImVec2(tabPos.x + tabWidth * 0.5f - 20, tabPos.y + 15),
                         IM_COL32_WHITE, tabNames[i]);
    }
}

void CPUUIManager::DrawMoveLockButton(CPUDrawList* drawList) {
    if (!mainWindow || !drawList) return;
    
    ImVec2 windowPos = mainWindow->GetPos();
    ImVec2 windowSize = mainWindow->GetSize();
    
    // 计算按钮位置（悬浮窗上方中间）
    ImVec2 buttonPos = ImVec2(windowPos.x + (windowSize.x - 80) * 0.5f, windowPos.y - 90);
    ImVec2 buttonSize = ImVec2(80, 80);
    
    // 绘制按钮背景
    drawList->AddRectFilled(buttonPos,
                           ImVec2(buttonPos.x + buttonSize.x, buttonPos.y + buttonSize.y),
                           IM_COL32(50, 50, 55, 230), 12.0f);
    
    // 绘制边框
    drawList->AddRect(buttonPos,
                     ImVec2(buttonPos.x + buttonSize.x, buttonPos.y + buttonSize.y),
                     IM_COL32(100, 100, 100, 200), 12.0f, 0, 2.0f);
    
    // 绘制锁定/解锁图标
    ImVec2 iconPos = ImVec2(buttonPos.x + 25, buttonPos.y + 25);
    const char* iconText = windowCanMove ? "U" : "L"; // U=Unlock, L=Lock
    drawList->AddText(iconPos, IM_COL32_WHITE, iconText);
}

} // namespace CPURender

// ========== 全局函数实现 ==========
void InitCPUUI() {
    CPURender::CPUUIManager::GetInstance()->Initialize();
}

// RenderCPUUI 已废弃 - 渲染逻辑移到main.cpp中直接处理
// 保留此函数以保持向后兼容，但不再使用
void RenderCPUUI() {
    // 此函数不再使用 - 渲染在main.cpp中直接进行
}

void HandleCPUUITouch(const ImVec2& touchPos, bool isDown) {
    CPURender::CPUUIManager::GetInstance()->HandleTouch(touchPos, isDown);
}

void ToggleRenderMode() {
    // 切换配置并同步到渲染器
    config.CPU渲染模式 = !config.CPU渲染模式;
    
    if (config.CPU渲染模式) {
        CPURender::g_cpuRenderer.SetRenderMode(CPURender::RenderMode::CPU);
    } else {
        CPURender::g_cpuRenderer.SetRenderMode(CPURender::RenderMode::GPU);
    }
    
    saveConfig(); // 保存配置
}

bool IsCPURenderMode() {
    // 从配置读取渲染模式
    return config.CPU渲染模式;
}
