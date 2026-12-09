/*
 * CPUWindow - CPU悬浮窗系统
 * 模拟ImGui窗口功能，提供完全相同的API
 */

#ifndef CPU_WINDOW_H
#define CPU_WINDOW_H

#include "ImGui/imgui.h"
#include <string>
#include <vector>
#include <functional>
#include <cstdarg>

// 前置声明
namespace CPURender {
    class CPURenderer;
    enum class RenderMode;
    
    // 函数声明（在CPUWindow.cpp中实现）
    bool IsCPURenderMode();
    class CPUDrawList* GetCPUDrawList();
    CPURenderer* GetCPURenderer();
}

// 包含CPUDrawList完整定义
#include "CPUDrawList.h"

namespace CPURender {

// 简化的宏定义
#define IS_CPU_RENDER() CPURender::IsCPURenderMode()
#define IS_GPU_RENDER() (!CPURender::IsCPURenderMode())

// 窗口标志（与ImGui完全兼容）
typedef int CPUWindowFlags;
enum CPUWindowFlags_ {
    CPUWindowFlags_None                   = 0,
    CPUWindowFlags_NoTitleBar             = 1 << 0,
    CPUWindowFlags_NoResize               = 1 << 1,
    CPUWindowFlags_NoMove                 = 1 << 2,
    CPUWindowFlags_NoScrollbar            = 1 << 3,
    CPUWindowFlags_NoCollapse             = 1 << 4,
    CPUWindowFlags_NoSavedSettings        = 1 << 5,
    CPUWindowFlags_NoInputs               = 1 << 6,
    CPUWindowFlags_NoFocusOnAppearing     = 1 << 7,
    CPUWindowFlags_NoNav                  = 1 << 8,
};

// CPU窗口类
class CPUWindow {
public:
    std::string name;
    ImVec2 pos;
    ImVec2 size;
    ImVec2 contentPos;      // 内容区域起始位置
    ImVec2 contentSize;     // 内容区域大小
    float bgAlpha;
    CPUWindowFlags flags;
    bool* pOpen;
    bool visible;
    bool focused;
    bool hovered;
    bool moving;
    ImVec2 moveOffset;
    
    // 样式
    ImVec4 bgColor;
    ImVec4 titleBarColor;
    ImVec4 borderColor;
    float rounding;
    float titleBarHeight;
    float borderWidth;
    ImVec2 padding;
    
    CPUWindow(const std::string& name, bool* p_open = nullptr, CPUWindowFlags flags = 0)
        : name(name), pos(0, 0), size(400, 300), bgAlpha(0.95f), flags(flags),
          pOpen(p_open), visible(true), focused(false), hovered(false), moving(false),
          rounding(24.0f), titleBarHeight(60.0f), borderWidth(0.0f), padding(24, 24) {
        
        // 从ImGui样式获取颜色
        ImGuiStyle& style = ImGui::GetStyle();
        bgColor = style.Colors[ImGuiCol_WindowBg];
        titleBarColor = style.Colors[ImGuiCol_TitleBg];
        borderColor = style.Colors[ImGuiCol_Border];
        
        UpdateContentArea();
    }
    
    // 访问器方法
    void SetPos(const ImVec2& p) { pos = p; UpdateContentArea(); }
    void SetSize(const ImVec2& s) { size = s; UpdateContentArea(); }
    void SetBgAlpha(float alpha) { bgAlpha = alpha; }
    void SetDraggable(bool draggable) { 
        if (draggable) {
            flags &= ~CPUWindowFlags_NoMove;
        } else {
            flags |= CPUWindowFlags_NoMove;
        }
    }
    
    ImVec2 GetPos() const { return pos; }
    ImVec2 GetSize() const { return size; }
    ImVec2 GetContentPos() const { return contentPos; }
    ImVec2 GetContentSize() const { return contentSize; }
    
    // 绘制窗口（别名方法）
    void DrawWindow(CPUDrawList* drawList) {
        Draw(drawList);
    }
    
    // 触摸处理方法
    bool HandleTouch(const ImVec2& touchPos, bool isDown) {
        // 检查是否点击关闭按钮
        if (pOpen && isDown && IsCloseButtonHovered(touchPos)) {
            *pOpen = false;
            return true;
        }
        
        // 处理窗口拖拽
        if (!(flags & CPUWindowFlags_NoMove)) {
            if (isDown && IsTitleBarHovered(touchPos) && !moving) {
                moving = true;
                moveOffset = ImVec2(touchPos.x - pos.x, touchPos.y - pos.y);
                return true;
            } else if (moving && isDown) {
                pos = ImVec2(touchPos.x - moveOffset.x, touchPos.y - moveOffset.y);
                UpdateContentArea();
                return true;
            } else if (!isDown) {
                moving = false;
            }
        }
        
        return IsHovered(touchPos);
    }
    
    void UpdateContentArea() {
        contentPos = pos;
        contentSize = size;
        
        // 标题栏
        if (!(flags & CPUWindowFlags_NoTitleBar)) {
            contentPos.y += titleBarHeight;
            contentSize.y -= titleBarHeight;
        }
        
        // 内边距
        contentPos.x += padding.x;
        contentPos.y += padding.y;
        contentSize.x -= padding.x * 2;
        contentSize.y -= padding.y * 2;
    }
    
    void Draw(CPUDrawList* drawList) {
        if (!visible) return;
        
        UpdateContentArea();
        
        // 绘制背景
        ImU32 bgCol = ImGui::ColorConvertFloat4ToU32(ImVec4(bgColor.x, bgColor.y, bgColor.z, bgColor.w * bgAlpha));
        drawList->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), bgCol, rounding);
        
        // 绘制标题栏
        if (!(flags & CPUWindowFlags_NoTitleBar)) {
            ImU32 titleCol = ImGui::ColorConvertFloat4ToU32(titleBarColor);
            drawList->AddRectFilled(
                pos, 
                ImVec2(pos.x + size.x, pos.y + titleBarHeight), 
                titleCol, 
                rounding, 
                ImDrawFlags_RoundCornersTop
            );
            
            // 绘制标题文本
            ImVec2 textPos(pos.x + padding.x, pos.y + (titleBarHeight - ImGui::GetFontSize()) * 0.5f);
            drawList->AddText(textPos, IM_COL32_WHITE, name.c_str());
            
            // 关闭按钮
            if (pOpen) {
                float closeSize = titleBarHeight * 0.5f;
                ImVec2 closeCenter(pos.x + size.x - closeSize - padding.x, pos.y + titleBarHeight * 0.5f);
                drawList->AddCircleFilled(closeCenter, closeSize * 0.4f, IM_COL32(255, 0, 0, 200));
                
                // X标记
                float crossSize = closeSize * 0.2f;
                drawList->AddLine(
                    ImVec2(closeCenter.x - crossSize, closeCenter.y - crossSize),
                    ImVec2(closeCenter.x + crossSize, closeCenter.y + crossSize),
                    IM_COL32_WHITE, 2.0f
                );
                drawList->AddLine(
                    ImVec2(closeCenter.x + crossSize, closeCenter.y - crossSize),
                    ImVec2(closeCenter.x - crossSize, closeCenter.y + crossSize),
                    IM_COL32_WHITE, 2.0f
                );
            }
        }
        
        // 绘制边框
        if (borderWidth > 0) {
            ImU32 borderCol = ImGui::ColorConvertFloat4ToU32(borderColor);
            drawList->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), borderCol, rounding, 0, borderWidth);
        }
    }
    
    bool IsHovered(ImVec2 mousePos) {
        return mousePos.x >= pos.x && mousePos.x <= pos.x + size.x &&
               mousePos.y >= pos.y && mousePos.y <= pos.y + size.y;
    }
    
    bool IsTitleBarHovered(ImVec2 mousePos) {
        if (flags & CPUWindowFlags_NoTitleBar) return false;
        return mousePos.x >= pos.x && mousePos.x <= pos.x + size.x &&
               mousePos.y >= pos.y && mousePos.y <= pos.y + titleBarHeight;
    }
    
    bool IsCloseButtonHovered(ImVec2 mousePos) {
        if (!pOpen || (flags & CPUWindowFlags_NoTitleBar)) return false;
        float closeSize = titleBarHeight * 0.5f;
        ImVec2 closeCenter(pos.x + size.x - closeSize - padding.x, pos.y + titleBarHeight * 0.5f);
        float dx = mousePos.x - closeCenter.x;
        float dy = mousePos.y - closeCenter.y;
        return (dx * dx + dy * dy) <= (closeSize * closeSize);
    }
};

// CPU窗口管理器
class CPUWindowManager {
private:
    std::vector<CPUWindow*> windows;
    CPUWindow* currentWindow;
    CPUWindow* nextWindow;
    
    // 下一个窗口的预设属性
    ImVec2 nextWindowPos;
    ImVec2 nextWindowSize;
    float nextWindowBgAlpha;
    bool hasNextPos;
    bool hasNextSize;
    bool hasNextAlpha;
    
    // 当前绘制列表
    CPUDrawList* drawList;
    
    // 交互状态
    ImVec2 mousePos;
    bool mouseDown;
    bool mouseClicked;
    CPUWindow* movingWindow;
    
public:
    CPUWindowManager()
        : currentWindow(nullptr), nextWindow(nullptr), drawList(nullptr),
          hasNextPos(false), hasNextSize(false), hasNextAlpha(false),
          mouseDown(false), mouseClicked(false), movingWindow(nullptr),
          nextWindowBgAlpha(0.95f) {}
    
    ~CPUWindowManager() {
        for (auto* window : windows) {
            delete window;
        }
    }
    
    void SetDrawList(CPUDrawList* dl) {
        drawList = dl;
    }
    
    // 设置下一个窗口位置
    void SetNextWindowPos(const ImVec2& pos) {
        nextWindowPos = pos;
        hasNextPos = true;
    }
    
    // 设置下一个窗口大小
    void SetNextWindowSize(const ImVec2& size) {
        nextWindowSize = size;
        hasNextSize = true;
    }
    
    // 设置下一个窗口背景透明度
    void SetNextWindowBgAlpha(float alpha) {
        nextWindowBgAlpha = alpha;
        hasNextAlpha = true;
    }
    
    // 开始窗口
    bool Begin(const char* name, bool* p_open = nullptr, CPUWindowFlags flags = 0) {
        if (!drawList) return false;
        
        // 查找或创建窗口
        CPUWindow* window = nullptr;
        for (auto* w : windows) {
            if (w->name == name) {
                window = w;
                break;
            }
        }
        
        if (!window) {
            window = new CPUWindow(name, p_open, flags);
            windows.push_back(window);
        }
        
        // 应用预设属性
        if (hasNextPos) {
            window->pos = nextWindowPos;
            hasNextPos = false;
        }
        if (hasNextSize) {
            window->size = nextWindowSize;
            hasNextSize = false;
        }
        if (hasNextAlpha) {
            window->bgAlpha = nextWindowBgAlpha;
            hasNextAlpha = false;
        }
        
        currentWindow = window;
        nextWindow = window;
        
        // 检查窗口是否应该显示
        if (p_open && !(*p_open)) {
            window->visible = false;
            return false;
        }
        
        window->visible = true;
        return true;
    }
    
    // 结束窗口
    void End() {
        if (currentWindow && drawList) {
            currentWindow->Draw(drawList);
        }
        currentWindow = nullptr;
    }
    
    // 绘制所有窗口
    void DrawAll(CPUDrawList* dl) {
        drawList = dl;
        for (auto* window : windows) {
            if (window->visible) {
                window->Draw(dl);
            }
        }
    }
    
    // 处理输入
    void HandleInput(ImVec2 mouse, bool mousePressed) {
        mousePos = mouse;
        mouseClicked = (!mouseDown && mousePressed);
        mouseDown = mousePressed;
        
        if (mouseClicked) {
            // 检查点击的窗口
            for (auto* window : windows) {
                if (!window->visible) continue;
                
                // 检查关闭按钮
                if (window->IsCloseButtonHovered(mousePos)) {
                    if (window->pOpen) {
                        *(window->pOpen) = false;
                    }
                    continue;
                }
                
                // 检查标题栏拖动
                if (window->IsTitleBarHovered(mousePos) && !(window->flags & CPUWindowFlags_NoMove)) {
                    movingWindow = window;
                    window->moveOffset = ImVec2(mousePos.x - window->pos.x, mousePos.y - window->pos.y);
                    break;
                }
            }
        }
        
        // 处理拖动
        if (mouseDown && movingWindow) {
            movingWindow->pos = ImVec2(mousePos.x - movingWindow->moveOffset.x, mousePos.y - movingWindow->moveOffset.y);
        }
        
        if (!mouseDown) {
            movingWindow = nullptr;
        }
    }
    
    // 获取当前窗口
    CPUWindow* GetCurrentWindow() {
        return currentWindow;
    }
    
    // 清理
    void Clear() {
        for (auto* window : windows) {
            delete window;
        }
        windows.clear();
        currentWindow = nullptr;
        nextWindow = nullptr;
        movingWindow = nullptr;
    }
};

// 全局窗口管理器
extern CPUWindowManager g_cpuWindowManager;

// ===== ImGui兼容API =====

// 在CPU渲染模式下使用这些函数代替ImGui
namespace CPU {
    inline void SetNextWindowPos(const ImVec2& pos) {
        if (IS_CPU_RENDER()) {
            g_cpuWindowManager.SetNextWindowPos(pos);
        } else {
            ImGui::SetNextWindowPos(pos);
        }
    }
    
    inline void SetNextWindowSize(const ImVec2& size) {
        if (IS_CPU_RENDER()) {
            g_cpuWindowManager.SetNextWindowSize(size);
        } else {
            ImGui::SetNextWindowSize(size);
        }
    }
    
    inline void SetNextWindowBgAlpha(float alpha) {
        if (IS_CPU_RENDER()) {
            g_cpuWindowManager.SetNextWindowBgAlpha(alpha);
        } else {
            ImGui::SetNextWindowBgAlpha(alpha);
        }
    }
    
    inline bool Begin(const char* name, bool* p_open = nullptr, ImGuiWindowFlags flags = 0) {
        if (IS_CPU_RENDER()) {
            return g_cpuWindowManager.Begin(name, p_open, (CPUWindowFlags)flags);
        } else {
            return ImGui::Begin(name, p_open, flags);
        }
    }
    
    inline void End() {
        if (IS_CPU_RENDER()) {
            g_cpuWindowManager.End();
        } else {
            ImGui::End();
        }
    }
    
    // UI控件 - CPU版本
    inline void Text(const char* fmt, ...) {
        if (IS_CPU_RENDER()) {
            CPUWindow* window = g_cpuWindowManager.GetCurrentWindow();
            if (window) {
                static char buffer[512];
                va_list args;
                va_start(args, fmt);
                vsnprintf(buffer, sizeof(buffer), fmt, args);
                va_end(args);
                
                // 简单文本绘制（占位实现）
                CPUDrawList* drawList = GetCPUDrawList();
                if (drawList) {
                    static float yOffset = 0;
                    ImVec2 textPos(window->contentPos.x, window->contentPos.y + yOffset);
                    drawList->AddText(textPos, IM_COL32_WHITE, buffer);
                    yOffset += ImGui::GetFontSize() + 5;
                }
            }
        } else {
            va_list args;
            va_start(args, fmt);
            ImGui::TextV(fmt, args);
            va_end(args);
        }
    }
    
    inline void Separator() {
        if (IS_CPU_RENDER()) {
            CPUWindow* window = g_cpuWindowManager.GetCurrentWindow();
            CPUDrawList* drawList = GetCPUDrawList();
            if (window && drawList) {
                static float yOffset = 0;
                yOffset += 10;
                ImVec2 p1(window->contentPos.x, window->contentPos.y + yOffset);
                ImVec2 p2(window->contentPos.x + window->contentSize.x, window->contentPos.y + yOffset);
                drawList->AddLine(p1, p2, IM_COL32(100, 100, 100, 255));
                yOffset += 10;
            }
        } else {
            ImGui::Separator();
        }
    }
}

} // namespace CPURender

#endif // CPU_WINDOW_H

