/*
 * CPU渲染图元绘制核心
 * 提供纯CPU的像素级图形绘制
 * 兼容ImGui颜色格式
 */

#ifndef CPU_GRAPHICS_H
#define CPU_GRAPHICS_H

#include <cstdint>
#include <cmath>
#include <algorithm>
#include <cstring>

namespace CPURender {

// ===== 颜色工具 =====
inline uint32_t RGBA(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return r | (g << 8) | (b << 16) | (a << 24);
}

// ImGui颜色格式转换 (ABGR -> RGBA)
inline uint32_t ImColorToRGBA(uint32_t imColor) {
    uint8_t a = (imColor >> 24) & 0xFF;
    uint8_t b = (imColor >> 16) & 0xFF;
    uint8_t g = (imColor >> 8) & 0xFF;
    uint8_t r = imColor & 0xFF;
    return RGBA(r, g, b, a);
}

// ===== Alpha混合 =====
inline uint32_t BlendAlpha(uint32_t fg, uint32_t bg) {
    uint8_t a = (fg >> 24) & 0xFF;
    
    if (a == 255) return fg;
    if (a == 0) return bg;
    
    uint8_t r = fg & 0xFF;
    uint8_t g = (fg >> 8) & 0xFF;
    uint8_t b = (fg >> 16) & 0xFF;
    
    uint8_t br = bg & 0xFF;
    uint8_t bg_ = (bg >> 8) & 0xFF;
    uint8_t bb = (bg >> 16) & 0xFF;
    
    uint8_t nr = (r * a + br * (255 - a)) / 255;
    uint8_t ng = (g * a + bg_ * (255 - a)) / 255;
    uint8_t nb = (b * a + bb * (255 - a)) / 255;
    
    return RGBA(nr, ng, nb, 255);
}

// ===== 像素操作 =====
inline void PutPixel(uint32_t* pixels, int stride, int width, int height, 
                     int x, int y, uint32_t color) {
    if (x < 0 || x >= width || y < 0 || y >= height) return;
    
    uint32_t* dst = pixels + y * stride + x;
    uint8_t a = (color >> 24) & 0xFF;
    
    if (a == 255) {
        *dst = color;
    } else if (a > 0) {
        *dst = BlendAlpha(color, *dst);
    }
}

inline void PutPixelFast(uint32_t* pixels, int stride, int width, int height,
                         int x, int y, uint32_t color) {
    if (x < 0 || x >= width || y < 0 || y >= height) return;
    pixels[y * stride + x] = color;
}

// ===== 直线绘制 (Bresenham算法) =====
inline void DrawLine(uint32_t* pixels, int stride, int width, int height,
                     int x0, int y0, int x1, int y1, uint32_t color) {
    int dx = abs(x1 - x0);
    int dy = -abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    
    while (true) {
        PutPixel(pixels, stride, width, height, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

// 浮点版本（用于抗锯齿）
inline void DrawLineF(uint32_t* pixels, int stride, int width, int height,
                      float x0, float y0, float x1, float y1, uint32_t color) {
    DrawLine(pixels, stride, width, height,
             (int)(x0 + 0.5f), (int)(y0 + 0.5f),
             (int)(x1 + 0.5f), (int)(y1 + 0.5f), color);
}

// 粗线绘制
inline void DrawLineThick(uint32_t* pixels, int stride, int width, int height,
                          int x0, int y0, int x1, int y1, uint32_t color, float thickness) {
    if (thickness <= 1.0f) {
        DrawLine(pixels, stride, width, height, x0, y0, x1, y1, color);
        return;
    }
    
    int dx = x1 - x0;
    int dy = y1 - y0;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len == 0) return;
    
    float nx = -dy / len;
    float ny = dx / len;
    
    int halfThick = (int)(thickness / 2.0f);
    for (int t = -halfThick; t <= halfThick; t++) {
        int sx0 = x0 + nx * t;
        int sy0 = y0 + ny * t;
        int sx1 = x1 + nx * t;
        int sy1 = y1 + ny * t;
        DrawLine(pixels, stride, width, height, sx0, sy0, sx1, sy1, color);
    }
}

// ===== 矩形绘制 =====
inline void DrawRect(uint32_t* pixels, int stride, int width, int height,
                     int x0, int y0, int x1, int y1, uint32_t color) {
    DrawLine(pixels, stride, width, height, x0, y0, x1, y0, color);
    DrawLine(pixels, stride, width, height, x0, y1, x1, y1, color);
    DrawLine(pixels, stride, width, height, x0, y0, x0, y1, color);
    DrawLine(pixels, stride, width, height, x1, y0, x1, y1, color);
}

inline void DrawRectFilled(uint32_t* pixels, int stride, int width, int height,
                           int x0, int y0, int x1, int y1, uint32_t color) {
    if (x0 > x1) std::swap(x0, x1);
    if (y0 > y1) std::swap(y0, y1);
    
    x0 = std::max(0, x0);
    y0 = std::max(0, y0);
    x1 = std::min(width - 1, x1);
    y1 = std::min(height - 1, y1);
    
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            PutPixel(pixels, stride, width, height, x, y, color);
        }
    }
}

// 圆角矩形（非inline，在cpp中实现）
void DrawRectRounded(uint32_t* pixels, int stride, int width, int height,
                     int x0, int y0, int x1, int y1, float radius, uint32_t color);

void DrawRectRoundedFilled(uint32_t* pixels, int stride, int width, int height,
                           int x0, int y0, int x1, int y1, float radius, uint32_t color);

// ===== 圆形绘制 (中点画圆算法) =====
inline void DrawCircle(uint32_t* pixels, int stride, int width, int height,
                       int cx, int cy, int radius, uint32_t color) {
    int x = 0, y = radius;
    int d = 1 - radius;
    
    auto plot8 = [&](int xp, int yp) {
        PutPixel(pixels, stride, width, height, cx + xp, cy + yp, color);
        PutPixel(pixels, stride, width, height, cx - xp, cy + yp, color);
        PutPixel(pixels, stride, width, height, cx + xp, cy - yp, color);
        PutPixel(pixels, stride, width, height, cx - xp, cy - yp, color);
        PutPixel(pixels, stride, width, height, cx + yp, cy + xp, color);
        PutPixel(pixels, stride, width, height, cx - yp, cy + xp, color);
        PutPixel(pixels, stride, width, height, cx + yp, cy - xp, color);
        PutPixel(pixels, stride, width, height, cx - yp, cy - xp, color);
    };
    
    while (x <= y) {
        plot8(x, y);
        if (d < 0) {
            d += 2 * x + 3;
        } else {
            d += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}

inline void DrawCircleFilled(uint32_t* pixels, int stride, int width, int height,
                             int cx, int cy, int radius, uint32_t color) {
    for (int y = -radius; y <= radius; y++) {
        for (int x = -radius; x <= radius; x++) {
            if (x * x + y * y <= radius * radius) {
                PutPixel(pixels, stride, width, height, cx + x, cy + y, color);
            }
        }
    }
}

// ===== 圆弧绘制 (用于ImGui的AddCircleArc) =====
inline void DrawCircleArc(uint32_t* pixels, int stride, int width, int height,
                          int cx, int cy, float radius, float angleMin, float angleMax,
                          uint32_t color, float thickness = 1.0f) {
    const int segments = (int)((angleMax - angleMin) / 6.0f) + 12;
    float angleStep = (angleMax - angleMin) / segments;
    
    float prevX = cx + cos(angleMin * M_PI / 180.0f) * radius;
    float prevY = cy + sin(angleMin * M_PI / 180.0f) * radius;
    
    for (int i = 1; i <= segments; i++) {
        float angle = angleMin + angleStep * i;
        float newX = cx + cos(angle * M_PI / 180.0f) * radius;
        float newY = cy + sin(angle * M_PI / 180.0f) * radius;
        
        if (thickness <= 1.0f) {
            DrawLineF(pixels, stride, width, height, prevX, prevY, newX, newY, color);
        } else {
            DrawLineThick(pixels, stride, width, height,
                         (int)prevX, (int)prevY, (int)newX, (int)newY, color, thickness);
        }
        
        prevX = newX;
        prevY = newY;
    }
}

// ===== 三角形绘制 =====
inline void DrawTriangle(uint32_t* pixels, int stride, int width, int height,
                         int x0, int y0, int x1, int y1, int x2, int y2, uint32_t color) {
    DrawLine(pixels, stride, width, height, x0, y0, x1, y1, color);
    DrawLine(pixels, stride, width, height, x1, y1, x2, y2, color);
    DrawLine(pixels, stride, width, height, x2, y2, x0, y0, color);
}

inline void DrawTriangleFilled(uint32_t* pixels, int stride, int width, int height,
                               int x0, int y0, int x1, int y1, int x2, int y2, uint32_t color) {
    // 扫描线填充算法
    if (y0 > y1) { std::swap(x0, x1); std::swap(y0, y1); }
    if (y0 > y2) { std::swap(x0, x2); std::swap(y0, y2); }
    if (y1 > y2) { std::swap(x1, x2); std::swap(y1, y2); }
    
    auto fillBottomFlatTriangle = [&](int tx0, int ty0, int tx1, int ty1, int tx2, int ty2) {
        float invslope1 = (float)(tx1 - tx0) / (ty1 - ty0);
        float invslope2 = (float)(tx2 - tx0) / (ty2 - ty0);
        float curx1 = tx0;
        float curx2 = tx0;
        
        for (int scanlineY = ty0; scanlineY <= ty1; scanlineY++) {
            DrawLine(pixels, stride, width, height, (int)curx1, scanlineY, (int)curx2, scanlineY, color);
            curx1 += invslope1;
            curx2 += invslope2;
        }
    };
    
    auto fillTopFlatTriangle = [&](int tx0, int ty0, int tx1, int ty1, int tx2, int ty2) {
        float invslope1 = (float)(tx2 - tx0) / (ty2 - ty0);
        float invslope2 = (float)(tx2 - tx1) / (ty2 - ty1);
        float curx1 = tx2;
        float curx2 = tx2;
        
        for (int scanlineY = ty2; scanlineY > ty0; scanlineY--) {
            DrawLine(pixels, stride, width, height, (int)curx1, scanlineY, (int)curx2, scanlineY, color);
            curx1 -= invslope1;
            curx2 -= invslope2;
        }
    };
    
    if (y1 == y2) {
        fillBottomFlatTriangle(x0, y0, x1, y1, x2, y2);
    } else if (y0 == y1) {
        fillTopFlatTriangle(x0, y0, x1, y1, x2, y2);
    } else {
        int x3 = (int)(x0 + ((float)(y1 - y0) / (float)(y2 - y0)) * (x2 - x0));
        int y3 = y1;
        fillBottomFlatTriangle(x0, y0, x1, y1, x3, y3);
        fillTopFlatTriangle(x1, y1, x3, y3, x2, y2);
    }
}

// ===== 清屏 =====
inline void ClearScreen(uint32_t* pixels, int stride, int width, int height, uint32_t color = 0) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            pixels[y * stride + x] = color;
        }
    }
}

// 快速清屏（memset）
inline void ClearScreenFast(uint32_t* pixels, int stride, int width, int height) {
    memset(pixels, 0, stride * height * 4);
}

} // namespace CPURender

#endif // CPU_GRAPHICS_H

