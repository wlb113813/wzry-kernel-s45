/*
 * CPUDrawList - 兼容ImGui ImDrawList API的CPU渲染列表
 * 提供与ImDrawList相同的接口，可无缝切换GPU/CPU渲染
 */

#ifndef CPU_DRAWLIST_H
#define CPU_DRAWLIST_H

#include "CPUGraphics.h"
#include "CPUImage.h"
#include "CPUTextRenderer.h"
#include "ImGui/imgui.h"
#include <vector>
#include <cmath>

namespace CPURender {

class CPUDrawList {
private:
    uint32_t* pixels;
    int stride;
    int width;
    int height;
    
    // 裁剪区域栈
    struct ClipRect {
        int x0, y0, x1, y1;
        ClipRect(int x0, int y0, int x1, int y1) : x0(x0), y0(y0), x1(x1), y1(y1) {}
    };
    std::vector<ClipRect> clipRectStack;
    
    // 检查点是否在裁剪区域内
    bool IsInClipRect(int x, int y) const {
        if (clipRectStack.empty()) return true;
        const ClipRect& clip = clipRectStack.back();
        return x >= clip.x0 && x <= clip.x1 && y >= clip.y0 && y <= clip.y1;
    }
    
public:
    CPUDrawList(uint32_t* pixels, int stride, int width, int height)
        : pixels(pixels), stride(stride), width(width), height(height) {}
    
    // ===== 基础图元 =====
    
    // 绘制线条
    void AddLine(const ImVec2& p1, const ImVec2& p2, ImU32 col, float thickness = 1.0f) {
        uint32_t color = ImColorToRGBA(col);
        if (thickness <= 1.0f) {
            DrawLine(pixels, stride, width, height,
                    (int)p1.x, (int)p1.y, (int)p2.x, (int)p2.y, color);
        } else {
            DrawLineThick(pixels, stride, width, height,
                         (int)p1.x, (int)p1.y, (int)p2.x, (int)p2.y, color, thickness);
        }
    }
    
    // 绘制矩形（空心）
    void AddRect(const ImVec2& p_min, const ImVec2& p_max, ImU32 col,
                 float rounding = 0.0f, ImDrawFlags flags = 0, float thickness = 1.0f) {
        uint32_t color = ImColorToRGBA(col);
        if (rounding > 0.0f) {
            DrawRectRounded(pixels, stride, width, height,
                           (int)p_min.x, (int)p_min.y, (int)p_max.x, (int)p_max.y,
                           rounding, color);
        } else {
            DrawRect(pixels, stride, width, height,
                    (int)p_min.x, (int)p_min.y, (int)p_max.x, (int)p_max.y, color);
        }
    }
    
    // 绘制矩形（填充）
    void AddRectFilled(const ImVec2& p_min, const ImVec2& p_max, ImU32 col,
                       float rounding = 0.0f, ImDrawFlags flags = 0) {
        uint32_t color = ImColorToRGBA(col);
        if (rounding > 0.0f) {
            DrawRectRoundedFilled(pixels, stride, width, height,
                                 (int)p_min.x, (int)p_min.y, (int)p_max.x, (int)p_max.y,
                                 rounding, color);
        } else {
            DrawRectFilled(pixels, stride, width, height,
                          (int)p_min.x, (int)p_min.y, (int)p_max.x, (int)p_max.y, color);
        }
    }
    
    // 绘制圆形（空心）
    void AddCircle(const ImVec2& center, float radius, ImU32 col,
                   int num_segments = 0, float thickness = 1.0f) {
        uint32_t color = ImColorToRGBA(col);
        DrawCircle(pixels, stride, width, height,
                  (int)center.x, (int)center.y, (int)radius, color);
    }
    
    // 绘制圆形（填充）
    void AddCircleFilled(const ImVec2& center, float radius, ImU32 col, int num_segments = 0) {
        uint32_t color = ImColorToRGBA(col);
        DrawCircleFilled(pixels, stride, width, height,
                        (int)center.x, (int)center.y, (int)radius, color);
    }
    
    // 绘制圆弧 (ImGui风格：angleMin和angleMax以ImVec2表示)
    void AddCircleArc(const ImVec2& center, float radius, const ImVec2& angles,
                     ImU32 col, int num_segments = 0, float thickness = 1.0f) {
        uint32_t color = ImColorToRGBA(col);
        DrawCircleArc(pixels, stride, width, height,
                     (int)center.x, (int)center.y, radius,
                     angles.x, angles.y, color, thickness);
    }
    
    // 绘制三角形（空心）
    void AddTriangle(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3,
                     ImU32 col, float thickness = 1.0f) {
        uint32_t color = ImColorToRGBA(col);
        DrawTriangle(pixels, stride, width, height,
                    (int)p1.x, (int)p1.y, (int)p2.x, (int)p2.y, (int)p3.x, (int)p3.y, color);
    }
    
    // 绘制三角形（填充）
    void AddTriangleFilled(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, ImU32 col) {
        uint32_t color = ImColorToRGBA(col);
        DrawTriangleFilled(pixels, stride, width, height,
                          (int)p1.x, (int)p1.y, (int)p2.x, (int)p2.y, (int)p3.x, (int)p3.y, color);
    }
    
    // ===== 图片绘制 =====
    
    // 绘制图片（完整版本）
    void AddImage(ImTextureID user_texture_id,
                  const ImVec2& p_min, const ImVec2& p_max,
                  const ImVec2& uv_min = ImVec2(0, 0), const ImVec2& uv_max = ImVec2(1, 1),
                  ImU32 col = IM_COL32_WHITE) {
        if (!user_texture_id) return;
        
        // 尝试从纹理管理器获取CPU纹理
        CPUTexture* texture = CPUTextureManager::Instance().GetTexture(user_texture_id);
        
        if (!texture) {
            // 如果没有CPU纹理，绘制占位符矩形
            DrawRectFilled(pixels, stride, width, height,
                          (int)p_min.x, (int)p_min.y, (int)p_max.x, (int)p_max.y,
                          0xFF808080); // 灰色占位
            return;
        }
        
        uint32_t tintColor = ImColorToRGBA(col);
        
        if (uv_min.x == 0 && uv_min.y == 0 && uv_max.x == 1 && uv_max.y == 1) {
            // 标准绘制
            DrawImage(pixels, stride, width, height, texture,
                     p_min.x, p_min.y, p_max.x, p_max.y, tintColor);
        } else {
            // 带UV坐标
            DrawImageUV(pixels, stride, width, height, texture,
                       p_min.x, p_min.y, p_max.x, p_max.y,
                       uv_min.x, uv_min.y, uv_max.x, uv_max.y, tintColor);
        }
    }
    
    // ===== 文本绘制 =====
    
    // 简单文本绘制 - 使用8x8点阵字体
    void AddText(const ImFont* font, float font_size, const ImVec2& pos,
                 ImU32 col, const char* text_begin, const char* text_end = NULL) {
        if (!text_begin) return;
        
        uint32_t color = ImColorToRGBA(col);
        
        // 根据字体大小计算缩放比例（基础8x8，按需放大）
        int scale = (int)(font_size / 8.0f);
        if (scale < 1) scale = 1;
        if (scale > 4) scale = 4; // 最大4倍
        
        // 复制字符串以支持text_end
        if (text_end) {
            size_t len = text_end - text_begin;
            char* temp = new char[len + 1];
            strncpy(temp, text_begin, len);
            temp[len] = '\0';
            RenderText8x8(pixels, stride, width, height, (int)pos.x, (int)pos.y, temp, color, scale);
            delete[] temp;
        } else {
            RenderText8x8(pixels, stride, width, height, (int)pos.x, (int)pos.y, text_begin, color, scale);
        }
    }
    
    // 简单文本绘制（使用当前字体）
    void AddText(const ImVec2& pos, ImU32 col, const char* text_begin, const char* text_end = NULL) {
        // 使用固定字体大小16（2倍8x8）
        AddText(nullptr, 16.0f, pos, col, text_begin, text_end);
    }
    
    // 计算文本大小
    ImVec2 CalcTextSize(const char* text_begin, const char* text_end = NULL) {
        if (!text_begin) return ImVec2(0, 0);
        
        int len = text_end ? (int)(text_end - text_begin) : strlen(text_begin);
        int scale = 2; // 默认2倍缩放
        
        float w = CalcTextWidth8x8(text_begin, scale);
        float h = CalcTextHeight8x8(text_begin, scale);
        
        return ImVec2(w, h);
    }
    
    // ===== 裁剪区域 =====
    
    void PushClipRect(const ImVec2& clip_rect_min, const ImVec2& clip_rect_max,
                      bool intersect_with_current_clip_rect = false) {
        int x0 = (int)clip_rect_min.x;
        int y0 = (int)clip_rect_min.y;
        int x1 = (int)clip_rect_max.x;
        int y1 = (int)clip_rect_max.y;
        
        if (intersect_with_current_clip_rect && !clipRectStack.empty()) {
            const ClipRect& current = clipRectStack.back();
            x0 = std::max(x0, current.x0);
            y0 = std::max(y0, current.y0);
            x1 = std::min(x1, current.x1);
            y1 = std::min(y1, current.y1);
        }
        
        clipRectStack.push_back(ClipRect(x0, y0, x1, y1));
    }
    
    void PushClipRectFullScreen() {
        clipRectStack.push_back(ClipRect(0, 0, width - 1, height - 1));
    }
    
    void PopClipRect() {
        if (!clipRectStack.empty()) {
            clipRectStack.pop_back();
        }
    }
    
    // ===== 实用工具 =====
    
    void Clear(uint32_t color = 0) {
        ClearScreenFast(pixels, stride, width, height);
    }
    
    // 获取缓冲区信息
    int GetWidth() const { return width; }
    int GetHeight() const { return height; }
    uint32_t* GetPixels() const { return pixels; }
};

} // namespace CPURender

#endif // CPU_DRAWLIST_H

