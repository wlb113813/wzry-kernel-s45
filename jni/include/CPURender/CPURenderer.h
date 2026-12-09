/*
 * CPURenderer - CPU渲染管理器
 * 管理ANativeWindow的CPU渲染流程
 * 提供渲染模式切换功能
 */

#ifndef CPU_RENDERER_H
#define CPU_RENDERER_H

#include "CPUDrawList.h"
#include "CPUImage.h"
#include <android/native_window.h>
#include <functional>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#ifndef IM_PI
#define IM_PI 3.14159265358979323846f
#endif

namespace CPURender {

// 渲染模式枚举
enum class RenderMode {
    GPU,    // GPU渲染 (Vulkan/OpenGL)
    CPU     // CPU渲染 (纯软件渲染)
};

// CPU渲染器类
class CPURenderer {
private:
    ANativeWindow* nativeWindow;
    ANativeWindow_Buffer buffer;
    CPUDrawList* drawList;
    RenderMode currentMode;
    bool locked;
    
public:
    CPURenderer()
        : nativeWindow(nullptr), drawList(nullptr),
          currentMode(RenderMode::GPU), locked(false) {
        memset(&buffer, 0, sizeof(buffer));
    }
    
    ~CPURenderer() {
        if (locked) {
            Unlock();
        }
        if (drawList) {
            delete drawList;
            drawList = nullptr;
        }
    }
    
    // 设置ANativeWindow
    void SetNativeWindow(ANativeWindow* window) {
        nativeWindow = window;
    }
    
    // 获取当前渲染模式
    RenderMode GetRenderMode() const {
        return currentMode;
    }
    
    // 设置渲染模式
    void SetRenderMode(RenderMode mode) {
        currentMode = mode;
    }
    
    // 切换渲染模式
    void ToggleRenderMode() {
        currentMode = (currentMode == RenderMode::GPU) ? RenderMode::CPU : RenderMode::GPU;
    }
    
    // 锁定缓冲区（CPU渲染模式）
    bool Lock() {
        if (!nativeWindow || currentMode != RenderMode::CPU) {
            return false;
        }
        
        if (locked) {
            return true;
        }
        
        // 设置缓冲区格式为RGBA_8888
        ANativeWindow_setBuffersGeometry(nativeWindow, 0, 0, WINDOW_FORMAT_RGBA_8888);
        
        // 锁定缓冲区
        if (ANativeWindow_lock(nativeWindow, &buffer, nullptr) != 0) {
            return false;
        }
        
        locked = true;
        
        // 创建CPUDrawList
        if (drawList) {
            delete drawList;
        }
        
        drawList = new CPUDrawList(
            static_cast<uint32_t*>(buffer.bits),
            buffer.stride,
            buffer.width,
            buffer.height
        );
        
        // 清空缓冲区
        memset(buffer.bits, 0x00, buffer.stride * buffer.height * 4);
        
        return true;
    }
    
    // 解锁并提交（CPU渲染模式）
    bool Unlock() {
        if (!nativeWindow || !locked) {
            return false;
        }
        
        // 提交缓冲区到屏幕
        ANativeWindow_unlockAndPost(nativeWindow);
        
        locked = false;
        
        // 清理DrawList
        if (drawList) {
            delete drawList;
            drawList = nullptr;
        }
        
        return true;
    }
    
    // 获取CPUDrawList
    CPUDrawList* GetDrawList() {
        return drawList;
    }
    
    // 获取缓冲区信息
    int GetWidth() const {
        return buffer.width;
    }
    
    int GetHeight() const {
        return buffer.height;
    }
    
    // 帧绘制封装
    template<typename DrawFunc>
    void RenderFrame(DrawFunc drawCallback) {
        if (currentMode == RenderMode::CPU) {
            if (Lock()) {
                drawCallback(drawList);
                Unlock();
            }
        }
        // GPU模式由外部ImGui处理
    }
};

// 全局CPU渲染器实例
extern CPURenderer g_cpuRenderer;

// ===== 便捷宏定义 =====

// 渲染模式判断
#define IS_CPU_RENDER() (CPURender::g_cpuRenderer.GetRenderMode() == CPURender::RenderMode::CPU)
#define IS_GPU_RENDER() (CPURender::g_cpuRenderer.GetRenderMode() == CPURender::RenderMode::GPU)

// 获取绘制列表（自动判断GPU/CPU）
#define GET_DRAW_LIST() (IS_CPU_RENDER() ? \
    (void*)CPURender::g_cpuRenderer.GetDrawList() : \
    (void*)ImGui::GetBackgroundDrawList())

// 统一的绘制接口包装器
class UnifiedDrawList {
private:
    void* drawList;  // ImDrawList* 或 CPUDrawList*
    bool isCPU;
    
public:
    UnifiedDrawList() {
        isCPU = IS_CPU_RENDER();
        if (isCPU) {
            drawList = CPURender::g_cpuRenderer.GetDrawList();
        } else {
            drawList = ImGui::GetBackgroundDrawList();
        }
    }
    
    // 绘制线条
    void AddLine(const ImVec2& p1, const ImVec2& p2, ImU32 col, float thickness = 1.0f) {
        if (isCPU) {
            ((CPUDrawList*)drawList)->AddLine(p1, p2, col, thickness);
        } else {
            ((ImDrawList*)drawList)->AddLine(p1, p2, col, thickness);
        }
    }
    
    // 绘制矩形
    void AddRect(const ImVec2& p_min, const ImVec2& p_max, ImU32 col,
                 float rounding = 0.0f, ImDrawFlags flags = 0, float thickness = 1.0f) {
        if (isCPU) {
            ((CPUDrawList*)drawList)->AddRect(p_min, p_max, col, rounding, flags, thickness);
        } else {
            ((ImDrawList*)drawList)->AddRect(p_min, p_max, col, rounding, flags, thickness);
        }
    }
    
    // 绘制填充矩形
    void AddRectFilled(const ImVec2& p_min, const ImVec2& p_max, ImU32 col,
                       float rounding = 0.0f, ImDrawFlags flags = 0) {
        if (isCPU) {
            ((CPUDrawList*)drawList)->AddRectFilled(p_min, p_max, col, rounding, flags);
        } else {
            ((ImDrawList*)drawList)->AddRectFilled(p_min, p_max, col, rounding, flags);
        }
    }
    
    // 绘制圆形
    void AddCircle(const ImVec2& center, float radius, ImU32 col,
                   int num_segments = 0, float thickness = 1.0f) {
        if (isCPU) {
            ((CPUDrawList*)drawList)->AddCircle(center, radius, col, num_segments, thickness);
        } else {
            ((ImDrawList*)drawList)->AddCircle(center, radius, col, num_segments, thickness);
        }
    }
    
    // 绘制填充圆形
    void AddCircleFilled(const ImVec2& center, float radius, ImU32 col, int num_segments = 0) {
        if (isCPU) {
            ((CPUDrawList*)drawList)->AddCircleFilled(center, radius, col, num_segments);
        } else {
            ((ImDrawList*)drawList)->AddCircleFilled(center, radius, col, num_segments);
        }
    }
    
    // 绘制圆弧
    void AddCircleArc(const ImVec2& center, float radius, const ImVec2& angles,
                     ImU32 col, int num_segments = 0, float thickness = 1.0f) {
        if (isCPU) {
            ((CPUDrawList*)drawList)->AddCircleArc(center, radius, angles, col, num_segments, thickness);
        } else {
            // ImGui标准API需要转换
            float angleMin = angles.x * IM_PI / 180.0f;
            float angleMax = angles.y * IM_PI / 180.0f;
            ((ImDrawList*)drawList)->PathArcTo(center, radius, angleMin, angleMax, num_segments);
            ((ImDrawList*)drawList)->PathStroke(col, 0, thickness);
        }
    }
    
    // 绘制三角形
    void AddTriangle(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3,
                     ImU32 col, float thickness = 1.0f) {
        if (isCPU) {
            ((CPUDrawList*)drawList)->AddTriangle(p1, p2, p3, col, thickness);
        } else {
            ((ImDrawList*)drawList)->AddTriangle(p1, p2, p3, col, thickness);
        }
    }
    
    // 绘制填充三角形
    void AddTriangleFilled(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, ImU32 col) {
        if (isCPU) {
            ((CPUDrawList*)drawList)->AddTriangleFilled(p1, p2, p3, col);
        } else {
            ((ImDrawList*)drawList)->AddTriangleFilled(p1, p2, p3, col);
        }
    }
    
    // 绘制图片
    void AddImage(ImTextureID user_texture_id,
                  const ImVec2& p_min, const ImVec2& p_max,
                  const ImVec2& uv_min = ImVec2(0, 0), const ImVec2& uv_max = ImVec2(1, 1),
                  ImU32 col = IM_COL32_WHITE) {
        if (isCPU) {
            ((CPUDrawList*)drawList)->AddImage(user_texture_id, p_min, p_max, uv_min, uv_max, col);
        } else {
            ((ImDrawList*)drawList)->AddImage(user_texture_id, p_min, p_max, uv_min, uv_max, col);
        }
    }
    
    // 绘制文本
    void AddText(const ImVec2& pos, ImU32 col, const char* text_begin, const char* text_end = NULL) {
        if (isCPU) {
            ((CPUDrawList*)drawList)->AddText(pos, col, text_begin, text_end);
        } else {
            ((ImDrawList*)drawList)->AddText(pos, col, text_begin, text_end);
        }
    }
    
    void AddText(const ImFont* font, float font_size, const ImVec2& pos,
                 ImU32 col, const char* text_begin, const char* text_end = NULL) {
        if (isCPU) {
            ((CPUDrawList*)drawList)->AddText(font, font_size, pos, col, text_begin, text_end);
        } else {
            // ImDrawList::AddText 需要非const ImFont*
            ((ImDrawList*)drawList)->AddText(const_cast<ImFont*>(font), font_size, pos, col, text_begin, text_end);
        }
    }
    
    // 获取原始指针（用于特殊情况）
    ImDrawList* GetImDrawList() {
        return isCPU ? nullptr : (ImDrawList*)drawList;
    }
    
    CPUDrawList* GetCPUDrawList() {
        return isCPU ? (CPUDrawList*)drawList : nullptr;
    }
};

} // namespace CPURender

#endif // CPU_RENDERER_H

