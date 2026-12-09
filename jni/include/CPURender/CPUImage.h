/*
 * CPU图片/纹理处理模块
 * 支持从内存加载图片并进行CPU绘制
 * 兼容Vulkan纹理ID
 */

#ifndef CPU_IMAGE_H
#define CPU_IMAGE_H

#include <cstdint>
#include <map>
#include <cstring>
#include "CPUGraphics.h"

// 前置声明ImTextureID类型
#ifndef ImTextureID
typedef unsigned long long ImTextureID;
#endif

namespace CPURender {

// CPU纹理结构
struct CPUTexture {
    uint32_t* pixels;    // RGBA像素数据
    int width;
    int height;
    bool owned;          // 是否拥有内存所有权
    
    CPUTexture() : pixels(nullptr), width(0), height(0), owned(false) {}
    
    ~CPUTexture() {
        if (owned && pixels) {
            delete[] pixels;
        }
    }
    
    // 从GPU纹理ID创建（仅占位符）
    static CPUTexture* FromVulkanTexture(void* vkTextureID) {
        // 这里暂时返回空，实际使用时需要从GPU读取纹理数据
        return nullptr;
    }
    
    // 从原始RGBA数据创建
    static CPUTexture* FromRGBA(const uint8_t* data, int w, int h) {
        CPUTexture* tex = new CPUTexture();
        tex->width = w;
        tex->height = h;
        tex->pixels = new uint32_t[w * h];
        tex->owned = true;
        
        // 转换为uint32_t格式
        for (int i = 0; i < w * h; i++) {
            uint8_t r = data[i * 4 + 0];
            uint8_t g = data[i * 4 + 1];
            uint8_t b = data[i * 4 + 2];
            uint8_t a = data[i * 4 + 3];
            tex->pixels[i] = RGBA(r, g, b, a);
        }
        
        return tex;
    }
    
    // 获取像素
    uint32_t GetPixel(int x, int y) const {
        if (x < 0 || x >= width || y < 0 || y >= height) return 0;
        return pixels[y * width + x];
    }
};

// CPU纹理管理器
class CPUTextureManager {
private:
    std::map<void*, CPUTexture*> textures;
    
public:
    static CPUTextureManager& Instance() {
        static CPUTextureManager instance;
        return instance;
    }
    
    // 注册纹理
    void RegisterTexture(void* vkID, CPUTexture* cpuTexture) {
        textures[vkID] = cpuTexture;
    }
    
    // 获取纹理
    CPUTexture* GetTexture(void* vkID) {
        auto it = textures.find(vkID);
        return (it != textures.end()) ? it->second : nullptr;
    }
    
    // 获取纹理（支持ImTextureID）
    CPUTexture* GetTexture(ImTextureID textureID) {
        void* vkID = (void*)(uintptr_t)textureID;
        auto it = textures.find(vkID);
        return (it != textures.end()) ? it->second : nullptr;
    }
    
    // 清理
    void Clear() {
        for (auto& pair : textures) {
            delete pair.second;
        }
        textures.clear();
    }
    
    ~CPUTextureManager() {
        Clear();
    }
};

// ===== 图片绘制 =====

// 绘制图片（最近邻采样，快速但有锯齿）
inline void DrawImage(uint32_t* dstPixels, int dstStride, int dstWidth, int dstHeight,
                      CPUTexture* texture,
                      float x0, float y0, float x1, float y1,
                      uint32_t tintColor = 0xFFFFFFFF) {
    if (!texture || !texture->pixels) return;
    
    int dx0 = (int)x0;
    int dy0 = (int)y0;
    int dx1 = (int)x1;
    int dy1 = (int)y1;
    
    if (dx0 > dx1) std::swap(dx0, dx1);
    if (dy0 > dy1) std::swap(dy0, dy1);
    
    // 裁剪到屏幕范围
    if (dx1 < 0 || dy1 < 0 || dx0 >= dstWidth || dy0 >= dstHeight) return;
    
    int drawWidth = dx1 - dx0;
    int drawHeight = dy1 - dy0;
    
    if (drawWidth <= 0 || drawHeight <= 0) return;
    
    // 计算缩放比例
    float scaleX = (float)texture->width / drawWidth;
    float scaleY = (float)texture->height / drawHeight;
    
    bool needTint = (tintColor != 0xFFFFFFFF);
    uint8_t tintA = (tintColor >> 24) & 0xFF;
    uint8_t tintR = (tintColor >> 16) & 0xFF;
    uint8_t tintG = (tintColor >> 8) & 0xFF;
    uint8_t tintB = tintColor & 0xFF;
    
    // 绘制
    for (int dy = 0; dy < drawHeight; dy++) {
        int screenY = dy0 + dy;
        if (screenY < 0 || screenY >= dstHeight) continue;
        
        int srcY = (int)(dy * scaleY);
        if (srcY >= texture->height) srcY = texture->height - 1;
        
        for (int dx = 0; dx < drawWidth; dx++) {
            int screenX = dx0 + dx;
            if (screenX < 0 || screenX >= dstWidth) continue;
            
            int srcX = (int)(dx * scaleX);
            if (srcX >= texture->width) srcX = texture->width - 1;
            
            uint32_t srcColor = texture->pixels[srcY * texture->width + srcX];
            
            // 应用色调
            if (needTint) {
                uint8_t a = (srcColor >> 24) & 0xFF;
                uint8_t r = (srcColor >> 16) & 0xFF;
                uint8_t g = (srcColor >> 8) & 0xFF;
                uint8_t b = srcColor & 0xFF;
                
                r = (r * tintR) / 255;
                g = (g * tintG) / 255;
                b = (b * tintB) / 255;
                a = (a * tintA) / 255;
                
                srcColor = (a << 24) | (r << 16) | (g << 8) | b;
            }
            
            PutPixel(dstPixels, dstStride, dstWidth, dstHeight, screenX, screenY, srcColor);
        }
    }
}

// 绘制图片（带UV坐标）
inline void DrawImageUV(uint32_t* dstPixels, int dstStride, int dstWidth, int dstHeight,
                        CPUTexture* texture,
                        float x0, float y0, float x1, float y1,
                        float u0, float v0, float u1, float v1,
                        uint32_t tintColor = 0xFFFFFFFF) {
    if (!texture || !texture->pixels) return;
    
    int dx0 = (int)x0;
    int dy0 = (int)y0;
    int dx1 = (int)x1;
    int dy1 = (int)y1;
    
    if (dx0 > dx1) std::swap(dx0, dx1);
    if (dy0 > dy1) std::swap(dy0, dy1);
    
    if (dx1 < 0 || dy1 < 0 || dx0 >= dstWidth || dy0 >= dstHeight) return;
    
    int drawWidth = dx1 - dx0;
    int drawHeight = dy1 - dy0;
    
    if (drawWidth <= 0 || drawHeight <= 0) return;
    
    // UV范围
    int texX0 = (int)(u0 * texture->width);
    int texY0 = (int)(v0 * texture->height);
    int texX1 = (int)(u1 * texture->width);
    int texY1 = (int)(v1 * texture->height);
    
    int texWidth = texX1 - texX0;
    int texHeight = texY1 - texY0;
    
    if (texWidth <= 0 || texHeight <= 0) return;
    
    float scaleX = (float)texWidth / drawWidth;
    float scaleY = (float)texHeight / drawHeight;
    
    bool needTint = (tintColor != 0xFFFFFFFF);
    uint8_t tintA = (tintColor >> 24) & 0xFF;
    uint8_t tintR = (tintColor >> 16) & 0xFF;
    uint8_t tintG = (tintColor >> 8) & 0xFF;
    uint8_t tintB = tintColor & 0xFF;
    
    for (int dy = 0; dy < drawHeight; dy++) {
        int screenY = dy0 + dy;
        if (screenY < 0 || screenY >= dstHeight) continue;
        
        int srcY = texY0 + (int)(dy * scaleY);
        if (srcY < 0 || srcY >= texture->height) continue;
        
        for (int dx = 0; dx < drawWidth; dx++) {
            int screenX = dx0 + dx;
            if (screenX < 0 || screenX >= dstWidth) continue;
            
            int srcX = texX0 + (int)(dx * scaleX);
            if (srcX < 0 || srcX >= texture->width) continue;
            
            uint32_t srcColor = texture->pixels[srcY * texture->width + srcX];
            
            if (needTint) {
                uint8_t a = (srcColor >> 24) & 0xFF;
                uint8_t r = (srcColor >> 16) & 0xFF;
                uint8_t g = (srcColor >> 8) & 0xFF;
                uint8_t b = srcColor & 0xFF;
                
                r = (r * tintR) / 255;
                g = (g * tintG) / 255;
                b = (b * tintB) / 255;
                a = (a * tintA) / 255;
                
                srcColor = (a << 24) | (r << 16) | (g << 8) | b;
            }
            
            PutPixel(dstPixels, dstStride, dstWidth, dstHeight, screenX, screenY, srcColor);
        }
    }
}

// 绘制圆形图片（用于头像）
inline void DrawImageCircle(uint32_t* dstPixels, int dstStride, int dstWidth, int dstHeight,
                            CPUTexture* texture,
                            float cx, float cy, float radius) {
    if (!texture || !texture->pixels) return;
    
    int x0 = (int)(cx - radius);
    int y0 = (int)(cy - radius);
    int x1 = (int)(cx + radius);
    int y1 = (int)(cy + radius);
    
    float diameter = radius * 2.0f;
    float scaleX = texture->width / diameter;
    float scaleY = texture->height / diameter;
    
    for (int dy = y0; dy <= y1; dy++) {
        if (dy < 0 || dy >= dstHeight) continue;
        
        for (int dx = x0; dx <= x1; dx++) {
            if (dx < 0 || dx >= dstWidth) continue;
            
            // 检查是否在圆内
            float distX = dx - cx;
            float distY = dy - cy;
            if (distX * distX + distY * distY > radius * radius) continue;
            
            // 计算纹理坐标
            int srcX = (int)((dx - x0) * scaleX);
            int srcY = (int)((dy - y0) * scaleY);
            
            if (srcX >= 0 && srcX < texture->width && srcY >= 0 && srcY < texture->height) {
                uint32_t srcColor = texture->pixels[srcY * texture->width + srcX];
                PutPixel(dstPixels, dstStride, dstWidth, dstHeight, dx, dy, srcColor);
            }
        }
    }
}

} // namespace CPURender

#endif // CPU_IMAGE_H

