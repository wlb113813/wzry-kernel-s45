/*
 * CPUGraphics 实现文件 - 复杂图元实现
 */

#include "CPURender/CPUGraphics.h"
#include <cmath>

namespace CPURender {

// 圆角矩形 (空心)
void DrawRectRounded(uint32_t* pixels, int stride, int width, int height,
                     int x0, int y0, int x1, int y1, float radius, uint32_t color) {
    if (x0 > x1) std::swap(x0, x1);
    if (y0 > y1) std::swap(y0, y1);
    
    int w = x1 - x0;
    int h = y1 - y0;
    int r = (int)radius;
    
    r = std::min(r, std::min(w / 2, h / 2));
    
    if (r <= 0) {
        DrawRect(pixels, stride, width, height, x0, y0, x1, y1, color);
        return;
    }
    
    // 绘制四条边
    DrawLine(pixels, stride, width, height, x0 + r, y0, x1 - r, y0, color);  // 上
    DrawLine(pixels, stride, width, height, x0 + r, y1, x1 - r, y1, color);  // 下
    DrawLine(pixels, stride, width, height, x0, y0 + r, x0, y1 - r, color);  // 左
    DrawLine(pixels, stride, width, height, x1, y0 + r, x1, y1 - r, color);  // 右
    
    // 绘制四个圆角（使用圆弧）
    DrawCircleArc(pixels, stride, width, height, x0 + r, y0 + r, r, 180, 270, color, 1.0f);  // 左上
    DrawCircleArc(pixels, stride, width, height, x1 - r, y0 + r, r, 270, 360, color, 1.0f);  // 右上
    DrawCircleArc(pixels, stride, width, height, x1 - r, y1 - r, r, 0, 90, color, 1.0f);     // 右下
    DrawCircleArc(pixels, stride, width, height, x0 + r, y1 - r, r, 90, 180, color, 1.0f);   // 左下
}

// 圆角矩形 (填充)
void DrawRectRoundedFilled(uint32_t* pixels, int stride, int width, int height,
                           int x0, int y0, int x1, int y1, float radius, uint32_t color) {
    if (x0 > x1) std::swap(x0, x1);
    if (y0 > y1) std::swap(y0, y1);
    
    int w = x1 - x0;
    int h = y1 - y0;
    int r = (int)radius;
    
    r = std::min(r, std::min(w / 2, h / 2));
    
    if (r <= 0) {
        DrawRectFilled(pixels, stride, width, height, x0, y0, x1, y1, color);
        return;
    }
    
    // 填充中心矩形区域
    DrawRectFilled(pixels, stride, width, height, x0 + r, y0, x1 - r, y1, color);
    DrawRectFilled(pixels, stride, width, height, x0, y0 + r, x0 + r, y1 - r, color);
    DrawRectFilled(pixels, stride, width, height, x1 - r, y0 + r, x1, y1 - r, color);
    
    // 填充四个圆角
    auto fillQuarterCircle = [&](int cx, int cy, int quadrant) {
        for (int dy = -r; dy <= r; dy++) {
            for (int dx = -r; dx <= r; dx++) {
                if (dx * dx + dy * dy <= r * r) {
                    int px = cx + dx;
                    int py = cy + dy;
                    
                    bool inQuadrant = false;
                    switch (quadrant) {
                        case 0: inQuadrant = (dx <= 0 && dy <= 0); break; // 左上
                        case 1: inQuadrant = (dx >= 0 && dy <= 0); break; // 右上
                        case 2: inQuadrant = (dx >= 0 && dy >= 0); break; // 右下
                        case 3: inQuadrant = (dx <= 0 && dy >= 0); break; // 左下
                    }
                    
                    if (inQuadrant) {
                        PutPixel(pixels, stride, width, height, px, py, color);
                    }
                }
            }
        }
    };
    
    fillQuarterCircle(x0 + r, y0 + r, 0);  // 左上
    fillQuarterCircle(x1 - r, y0 + r, 1);  // 右上
    fillQuarterCircle(x1 - r, y1 - r, 2);  // 右下
    fillQuarterCircle(x0 + r, y1 - r, 3);  // 左下
}

} // namespace CPURender

