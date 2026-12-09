/*
 * CPU渲染集成示例
 * 展示如何在现有项目中使用CPU渲染系统
 */

#ifndef CPU_RENDER_EXAMPLE_H
#define CPU_RENDER_EXAMPLE_H

#include "CPURenderer.h"
#include "ImGui/imgui.h"

namespace CPURender {

// ===== 示例1: 基本集成 =====

/*
在main函数或初始化函数中设置ANativeWindow:

```cpp
#include "CPURender/CPURenderer.h"

// 在创建ANativeWindow后
CPURender::g_cpuRenderer.SetNativeWindow(window);

// 设置默认渲染模式（GPU）
CPURender::g_cpuRenderer.SetRenderMode(CPURender::RenderMode::GPU);
```
*/

// ===== 示例2: 渲染模式切换 =====

/*
切换CPU/GPU渲染模式:

```cpp
// 方式1: 直接切换
CPURender::g_cpuRenderer.ToggleRenderMode();

// 方式2: 设置指定模式
CPURender::g_cpuRenderer.SetRenderMode(CPURender::RenderMode::CPU);
CPURender::g_cpuRenderer.SetRenderMode(CPURender::RenderMode::GPU);

// 检查当前模式
if (CPURender::g_cpuRenderer.GetRenderMode() == CPURender::RenderMode::CPU) {
    // CPU渲染模式
} else {
    // GPU渲染模式
}
```
*/

// ===== 示例3: 使用统一绘制接口 =====

/*
推荐方式 - 使用UnifiedDrawList自动适配GPU/CPU:

```cpp
void DrawMyContent() {
    CPURender::UnifiedDrawList drawList;
    
    // 以下API在GPU和CPU模式下都能工作
    drawList.AddLine(ImVec2(100, 100), ImVec2(200, 200), IM_COL32(255, 0, 0, 255), 2.0f);
    drawList.AddRect(ImVec2(50, 50), ImVec2(150, 150), IM_COL32(0, 255, 0, 255));
    drawList.AddCircleFilled(ImVec2(300, 300), 50, IM_COL32(0, 0, 255, 255));
    drawList.AddImage(myTextureID, ImVec2(400, 400), ImVec2(500, 500));
}
```
*/

// ===== 示例4: 修改现有绘制代码 =====

/*
原代码（仅支持GPU）:
```cpp
ImDrawList* Draw = ImGui::GetBackgroundDrawList();
Draw->AddCircle(...);
Draw->AddImage(...);
```

修改为（支持GPU/CPU自动切换）:
```cpp
CPURender::UnifiedDrawList Draw;
Draw.AddCircle(...);
Draw.AddImage(...);
```

或者使用宏简化（需要在项目中定义）:
```cpp
#define AUTO_DRAW_LIST CPURender::UnifiedDrawList

AUTO_DRAW_LIST Draw;
Draw.AddCircle(...);
```
*/

// ===== 示例5: 渲染循环集成 =====

/*
在主渲染循环中添加CPU渲染支持:

```cpp
void RenderLoop() {
    while (running) {
        if (CPURender::g_cpuRenderer.GetRenderMode() == CPURender::RenderMode::CPU) {
            // CPU渲染模式
            if (CPURender::g_cpuRenderer.Lock()) {
                CPURender::CPUDrawList* drawList = CPURender::g_cpuRenderer.GetDrawList();
                
                // 绘制所有内容
                DrawGameContent(drawList);
                DrawUI(drawList);
                
                CPURender::g_cpuRenderer.Unlock();
            }
        } else {
            // GPU渲染模式（原有ImGui代码）
            graphics->BeginFrame();
            ImGui::NewFrame();
            
            DrawGameContent(ImGui::GetBackgroundDrawList());
            DrawUI(ImGui::GetBackgroundDrawList());
            
            ImGui::Render();
            graphics->EndFrame();
        }
        
        // 帧率控制
        usleep(8333); // ~120 FPS
    }
}
```
*/

// ===== 示例6: 纹理/图片处理 =====

/*
将Vulkan纹理注册到CPU渲染系统:

```cpp
// 1. 加载图片为CPU纹理
uint8_t* imageData = ...; // RGBA数据
int width = 256, height = 256;
CPURender::CPUTexture* cpuTexture = CPURender::CPUTexture::FromRGBA(imageData, width, height);

// 2. 注册到纹理管理器
void* vkTextureID = ...; // Vulkan纹理ID
CPURender::CPUTextureManager::Instance().RegisterTexture(vkTextureID, cpuTexture);

// 3. 使用（GPU和CPU模式下都能正常显示）
drawList.AddImage(vkTextureID, ImVec2(0, 0), ImVec2(256, 256));
```
*/

// ===== 示例7: 优化DrawGame.h中的绘制代码 =====

/*
修改 DrawGame.h 中的绘制函数:

原代码:
```cpp
void DrawHeroInfo(ImDrawList* Draw, int heroId, ...) {
    Draw->AddCircle(...);
    Draw->AddImage(headIcon, ...);
    Draw->AddText(...);
}
```

修改为:
```cpp
template<typename DrawListType>
void DrawHeroInfo(DrawListType* Draw, int heroId, ...) {
    Draw->AddCircle(...);
    Draw->AddImage(headIcon, ...);
    Draw->AddText(...);
}

// 使用时
CPURender::UnifiedDrawList drawList;
DrawHeroInfo(&drawList, heroId, ...);
```

或者使用动态判断:
```cpp
void DrawHeroInfo(int heroId, ...) {
    if (IS_CPU_RENDER()) {
        CPURender::CPUDrawList* Draw = CPURender::g_cpuRenderer.GetDrawList();
        Draw->AddCircle(...);
    } else {
        ImDrawList* Draw = ImGui::GetBackgroundDrawList();
        Draw->AddCircle(...);
    }
}
```
*/

// ===== 示例8: 性能监控 =====

/*
监控CPU/GPU渲染性能:

```cpp
#include <chrono>

void PerformanceMonitor() {
    static auto lastTime = std::chrono::steady_clock::now();
    static int frameCount = 0;
    static float fps = 0;
    
    auto currentTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - lastTime).count();
    
    frameCount++;
    if (duration >= 1000) {
        fps = frameCount * 1000.0f / duration;
        frameCount = 0;
        lastTime = currentTime;
        
        const char* mode = IS_CPU_RENDER() ? "CPU" : "GPU";
        printf("Render Mode: %s, FPS: %.2f\n", mode, fps);
    }
}
```
*/

// ===== 示例9: 运行时切换UI示例 =====

class RenderModeSwitcher {
public:
    static void DrawSwitchButton() {
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(200, 100), ImGuiCond_FirstUseEver);
        
        if (ImGui::Begin("Render Mode", nullptr, ImGuiWindowFlags_NoResize)) {
            const char* currentMode = IS_CPU_RENDER() ? "CPU" : "GPU";
            ImGui::Text("Current Mode: %s", currentMode);
            
            if (ImGui::Button("Toggle CPU/GPU", ImVec2(-1, 30))) {
                CPURender::g_cpuRenderer.ToggleRenderMode();
            }
            
            if (IS_CPU_RENDER()) {
                ImGui::TextColored(ImVec4(0, 1, 0, 1), "CPU Rendering Active");
                ImGui::Text("Benefits: High compatibility");
            } else {
                ImGui::TextColored(ImVec4(0, 0.5f, 1, 1), "GPU Rendering Active");
                ImGui::Text("Benefits: High performance");
            }
        }
        ImGui::End();
    }
};

// ===== 便捷宏定义 =====

// 在项目头文件中定义这些宏可以简化代码
#define UNIFIED_DRAW_LIST CPURender::UnifiedDrawList

// 使用示例:
/*
UNIFIED_DRAW_LIST drawList;
drawList.AddCircle(ImVec2(100, 100), 50, IM_COL32_WHITE);
*/

} // namespace CPURender

#endif // CPU_RENDER_EXAMPLE_H

