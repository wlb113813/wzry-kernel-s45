#ifndef CPU_UI_H
#define CPU_UI_H

#include "CPURender/CPUWindow.h"
#include "CPURender/CPUUIWidgets.h"
#include "CPURender/CPURenderer.h"
#include <vector>
#include <memory>

namespace CPURender {

// ========== CPU UI管理器 ==========
class CPUUIManager {
private:
    static CPUUIManager* instance;
    
    // 主窗口和用户窗口
    std::unique_ptr<CPUWindow> mainWindow;
    std::unique_ptr<CPUWindow> userWindow;
    
    // 当前活动的窗口
    bool showMainWindow;
    bool showUserWindow;
    
    // 窗口锁定状态
    bool windowCanMove;
    ImVec2 lockedPos;
    
    // 页面选择
    int selectedRoom;
    int selectedFunction;
    int selectedUserRoom;
    
    // UI组件列表
    std::vector<std::unique_ptr<CPUWidget>> widgets;
    
    // 触摸状态
    ImVec2 lastTouchPos;
    bool lastTouchDown;
    bool isDraggingWindow;
    bool isPressingButton;
    int pressedButtonId;
    ImVec2 dragOffset;
    
    // 私有构造函数
    CPUUIManager();
    
public:
    ~CPUUIManager();
    
    // 获取单例实例
    static CPUUIManager* GetInstance();
    
    // 初始化UI系统
    void Initialize();
    
    // 渲染UI
    void Render(CPUDrawList* drawList);
    
    // 处理触摸输入
    void HandleTouch(const ImVec2& touchPos, bool isDown);
    
    // 窗口控制
    void ShowMainWindow(bool show) { showMainWindow = show; }
    void ShowUserWindow(bool show) { showUserWindow = show; }
    bool IsMainWindowVisible() const { return showMainWindow; }
    bool IsUserWindowVisible() const { return showUserWindow; }
    
    // 切换窗口
    void ToggleWindow();
    
    // 设置窗口移动锁定
    void SetWindowMoveLock(bool locked);
    bool IsWindowMoveLocked() const { return !windowCanMove; }
    
    // 页面切换
    void SetSelectedRoom(int room) { selectedRoom = room; }
    int GetSelectedRoom() const { return selectedRoom; }
    
private:
    // 构建主窗口UI
    void BuildMainWindowUI();
    
    // 构建用户窗口UI
    void BuildUserWindowUI();
    
    // 渲染主窗口内容
    void RenderMainWindow(CPUDrawList* drawList);
    
    // 渲染用户窗口内容
    void RenderUserWindow(CPUDrawList* drawList);
    
    // 渲染主窗口各个页面
    void RenderHomePage(CPUDrawList* drawList);           // 主页
    void RenderBasicFunctionPage(CPUDrawList* drawList);  // 基础功能
    void RenderParamConfigPage(CPUDrawList* drawList);    // 参数配置
    void RenderColorSettingsPage(CPUDrawList* drawList);  // 颜色设置
    void RenderTouchFunctionPage(CPUDrawList* drawList);  // 触摸功能
    void RenderAimPage(CPUDrawList* drawList);            // 自瞄
    void RenderScriptPage(CPUDrawList* drawList);         // 换装
    void RenderKPMSettingsPage(CPUDrawList* drawList);    // KPM设置
    
    // 渲染用户窗口各个页面
    void RenderUserInfoPage(CPUDrawList* drawList);       // 用户信息
    void RenderSettingsPage(CPUDrawList* drawList);       // 设置
    void RenderColorCustomPage(CPUDrawList* drawList);    // 专业颜色自定义
    
    // 辅助函数
    void DrawRoomTabs(CPUDrawList* drawList, const ImVec2& pos);
    void DrawUserTabs(CPUDrawList* drawList, const ImVec2& pos);
    void DrawMoveLockButton(CPUDrawList* drawList);
};

} // namespace CPURender

// ========== 全局函数接口 ==========
// 初始化CPU UI系统
void InitCPUUI();

// 渲染CPU UI
void RenderCPUUI();

// 处理CPU UI触摸输入
void HandleCPUUITouch(const ImVec2& touchPos, bool isDown);

// 切换CPU/GPU渲染模式
void ToggleRenderMode();

// 获取当前渲染模式
bool IsCPURenderMode();

#endif // CPU_UI_H
