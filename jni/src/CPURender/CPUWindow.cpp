/*
 * CPUWindow 实现文件
 */

#include "CPURender/CPUWindow.h"
#include "CPURender/CPURenderer.h"  // 包含完整的CPURenderer定义

namespace CPURender {

// 全局窗口管理器实例
CPUWindowManager g_cpuWindowManager;

// 辅助函数实现（避免头文件循环依赖）
bool IsCPURenderMode() {
    return g_cpuRenderer.GetRenderMode() == RenderMode::CPU;
}

CPUDrawList* GetCPUDrawList() {
    return g_cpuRenderer.GetDrawList();
}

CPURenderer* GetCPURenderer() {
    return &g_cpuRenderer;
}

} // namespace CPURender

