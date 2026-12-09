#include "CPURender/CPUUIWidgets.h"
#include <cmath>
#include <algorithm>

namespace CPURender {

// ========== CPUButton实现 ==========
CPUButton::CPUButton(const std::string& text)
    : label(text)
    , normalColor(IM_COL32(60, 60, 65, 255))
    , hoverColor(IM_COL32(80, 80, 85, 255))
    , activeColor(IM_COL32(50, 120, 200, 255))
    , textColor(IM_COL32_WHITE)
    , isHovered(false)
    , isPressed(false)
    , onClick(nullptr)
{
    size = ImVec2(100, 40);
}

void CPUButton::SetColors(ImU32 normal, ImU32 hover, ImU32 active, ImU32 text) {
    normalColor = normal;
    hoverColor = hover;
    activeColor = active;
    textColor = text;
}

void CPUButton::Draw(CPUDrawList* drawList) {
    if (!visible) return;
    
    ImU32 bgColor = isPressed ? activeColor : (isHovered ? hoverColor : normalColor);
    
    // 绘制按钮背景
    drawList->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), bgColor, 8.0f);
    
    // 绘制边框
    drawList->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), IM_COL32(120, 120, 120, 200), 8.0f, 0, 1.5f);
    
    // 绘制文本（居中）
    ImVec2 textPos = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);
    drawList->AddText(textPos, textColor, label.c_str());
}

bool CPUButton::HandleTouch(const ImVec2& touchPos, bool isDown) {
    if (!visible || !enabled) return false;
    
    bool hovered = IsHovered(touchPos);
    
    if (isDown && hovered) {
        isPressed = true;
        isHovered = true;
        return true;
    } else if (!isDown && isPressed && hovered) {
        isPressed = false;
        isHovered = false;
        if (onClick) onClick();
        return true;
    } else {
        isPressed = false;
        isHovered = hovered;
    }
    
    return hovered;
}

// ========== CPUCheckbox实现 ==========
CPUCheckbox::CPUCheckbox(const std::string& text, bool* val)
    : label(text)
    , value(val)
    , bgColor(IM_COL32(40, 40, 45, 255))
    , checkColor(IM_COL32(50, 120, 200, 255))
    , textColor(IM_COL32_WHITE)
    , isHovered(false)
    , onChange(nullptr)
{
    size = ImVec2(200, 30);
}

void CPUCheckbox::SetColors(ImU32 bg, ImU32 check, ImU32 text) {
    bgColor = bg;
    checkColor = check;
    textColor = text;
}

void CPUCheckbox::Draw(CPUDrawList* drawList) {
    if (!visible) return;
    
    // 复选框大小
    float boxSize = size.y * 0.6f;
    ImVec2 boxPos = ImVec2(pos.x, pos.y + (size.y - boxSize) * 0.5f);
    
    // 绘制复选框背景
    ImU32 boxBg = isHovered ? IM_COL32(60, 60, 65, 255) : bgColor;
    drawList->AddRectFilled(boxPos, ImVec2(boxPos.x + boxSize, boxPos.y + boxSize), boxBg, 4.0f);
    
    // 绘制边框
    drawList->AddRect(boxPos, ImVec2(boxPos.x + boxSize, boxPos.y + boxSize), 
                     IM_COL32(120, 120, 120, 200), 4.0f, 0, 1.5f);
    
    // 如果选中，绘制勾选标记
    if (value && *value) {
        float padding = boxSize * 0.2f;
        drawList->AddRectFilled(
            ImVec2(boxPos.x + padding, boxPos.y + padding),
            ImVec2(boxPos.x + boxSize - padding, boxPos.y + boxSize - padding),
            checkColor, 2.0f
        );
    }
    
    // 绘制标签文本
    ImVec2 textPos = ImVec2(boxPos.x + boxSize + 10, pos.y + size.y * 0.5f);
    drawList->AddText(textPos, textColor, label.c_str());
}

bool CPUCheckbox::HandleTouch(const ImVec2& touchPos, bool isDown) {
    if (!visible || !enabled || !value) return false;
    
    bool hovered = IsHovered(touchPos);
    isHovered = hovered;
    
    if (isDown && hovered) {
        *value = !(*value);
        if (onChange) onChange(*value);
        return true;
    }
    
    return hovered;
}

// ========== CPUSlider实现 ==========
template<typename T>
CPUSlider<T>::CPUSlider(const std::string& text, T* val, T min, T max)
    : label(text)
    , value(val)
    , minValue(min)
    , maxValue(max)
    , bgColor(IM_COL32(40, 40, 45, 255))
    , fillColor(IM_COL32(50, 120, 200, 255))
    , grabColor(IM_COL32(70, 140, 220, 255))
    , textColor(IM_COL32_WHITE)
    , isDragging(false)
    , onChange(nullptr)
{
    size = ImVec2(200, 40);
}

template<typename T>
void CPUSlider<T>::SetColors(ImU32 bg, ImU32 fill, ImU32 grab, ImU32 text) {
    bgColor = bg;
    fillColor = fill;
    grabColor = grab;
    textColor = text;
}

template<typename T>
void CPUSlider<T>::Draw(CPUDrawList* drawList) {
    if (!visible || !value) return;
    
    // 滑块区域
    float sliderHeight = 8.0f;
    ImVec2 sliderPos = ImVec2(pos.x, pos.y + size.y * 0.5f);
    
    // 绘制背景轨道
    drawList->AddRectFilled(
        ImVec2(sliderPos.x, sliderPos.y - sliderHeight * 0.5f),
        ImVec2(sliderPos.x + size.x, sliderPos.y + sliderHeight * 0.5f),
        bgColor, 4.0f
    );
    
    // 计算当前值的位置
    float normalizedValue = (float)(*value - minValue) / (float)(maxValue - minValue);
    normalizedValue = std::max(0.0f, std::min(1.0f, normalizedValue));
    float grabX = sliderPos.x + normalizedValue * size.x;
    
    // 绘制填充部分
    drawList->AddRectFilled(
        ImVec2(sliderPos.x, sliderPos.y - sliderHeight * 0.5f),
        ImVec2(grabX, sliderPos.y + sliderHeight * 0.5f),
        fillColor, 4.0f
    );
    
    // 绘制滑块把手
    float grabRadius = 12.0f;
    drawList->AddCircleFilled(ImVec2(grabX, sliderPos.y), grabRadius, grabColor);
    drawList->AddCircle(ImVec2(grabX, sliderPos.y), grabRadius, IM_COL32_WHITE, 0, 2.0f);
    
    // 绘制标签和值
    char valueText[64];
    snprintf(valueText, sizeof(valueText), "%s: %d", label.c_str(), (int)*value);
    drawList->AddText(ImVec2(pos.x, pos.y), textColor, valueText);
}

template<typename T>
bool CPUSlider<T>::HandleTouch(const ImVec2& touchPos, bool isDown) {
    if (!visible || !enabled || !value) return false;
    
    if (isDown) {
        if (IsHovered(touchPos) || isDragging) {
            isDragging = true;
            
            // 更新值
            float normalizedPos = (touchPos.x - pos.x) / size.x;
            normalizedPos = std::max(0.0f, std::min(1.0f, normalizedPos));
            
            T newValue = minValue + (T)(normalizedPos * (maxValue - minValue));
            if (newValue != *value) {
                *value = newValue;
                if (onChange) onChange(*value);
            }
            
            return true;
        }
    } else {
        isDragging = false;
    }
    
    return isDragging;
}

// 显式实例化模板
template class CPUSlider<int>;
template class CPUSlider<float>;
template class CPUSlider<double>;

// ========== CPUTabBar实现 ==========
CPUTabBar::CPUTabBar(int* selected)
    : selectedTab(selected)
    , normalColor(IM_COL32(50, 50, 55, 255))
    , activeColor(IM_COL32(70, 140, 220, 255))
    , hoverColor(IM_COL32(60, 60, 65, 255))
    , textColor(IM_COL32_WHITE)
    , hoveredTab(-1)
    , onTabChange(nullptr)
{
    size = ImVec2(600, 50);
}

void CPUTabBar::SetColors(ImU32 normal, ImU32 active, ImU32 hover, ImU32 text) {
    normalColor = normal;
    activeColor = active;
    hoverColor = hover;
    textColor = text;
}

void CPUTabBar::Draw(CPUDrawList* drawList) {
    if (!visible || tabs.empty() || !selectedTab) return;
    
    float tabWidth = size.x / tabs.size();
    
    for (size_t i = 0; i < tabs.size(); ++i) {
        ImVec2 tabPos = ImVec2(pos.x + i * tabWidth, pos.y);
        ImVec2 tabEnd = ImVec2(tabPos.x + tabWidth, tabPos.y + size.y);
        
        // 确定标签颜色
        ImU32 tabColor = normalColor;
        if ((int)i == *selectedTab) {
            tabColor = activeColor;
        } else if ((int)i == hoveredTab) {
            tabColor = hoverColor;
        }
        
        // 绘制标签背景
        drawList->AddRectFilled(tabPos, tabEnd, tabColor, 8.0f);
        
        // 绘制边框
        drawList->AddRect(tabPos, tabEnd, IM_COL32(100, 100, 100, 150), 8.0f, 0, 1.0f);
        
        // 绘制标签文本（居中）
        ImVec2 textPos = ImVec2(tabPos.x + tabWidth * 0.5f, tabPos.y + size.y * 0.5f);
        drawList->AddText(textPos, textColor, tabs[i].c_str());
    }
}

bool CPUTabBar::HandleTouch(const ImVec2& touchPos, bool isDown) {
    if (!visible || !enabled || tabs.empty() || !selectedTab) return false;
    
    if (!IsHovered(touchPos)) {
        hoveredTab = -1;
        return false;
    }
    
    float tabWidth = size.x / tabs.size();
    int tabIndex = (int)((touchPos.x - pos.x) / tabWidth);
    
    if (tabIndex >= 0 && tabIndex < (int)tabs.size()) {
        hoveredTab = tabIndex;
        
        if (isDown && *selectedTab != tabIndex) {
            *selectedTab = tabIndex;
            if (onTabChange) onTabChange(*selectedTab);
            return true;
        }
    }
    
    return true;
}

// ========== CPULabel实现 ==========
CPULabel::CPULabel(const std::string& txt, ImU32 color)
    : text(txt)
    , textColor(color)
    , centered(false)
{
    size = ImVec2(200, 30);
}

void CPULabel::Draw(CPUDrawList* drawList) {
    if (!visible) return;
    
    ImVec2 textPos = pos;
    if (centered) {
        textPos = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);
    }
    
    drawList->AddText(textPos, textColor, text.c_str());
}

// ========== CPUScrollArea实现 ==========
CPUScrollArea::CPUScrollArea()
    : contentSize(0, 0)
    , scrollOffset(0, 0)
    , bgColor(IM_COL32(30, 30, 35, 200))
    , scrollbarColor(IM_COL32(80, 80, 85, 255))
    , isDragging(false)
    , dragStartPos(0, 0)
    , scrollStartOffset(0, 0)
{
    size = ImVec2(400, 600);
}

CPUScrollArea::~CPUScrollArea() {
    ClearChildren();
}

void CPUScrollArea::ClearChildren() {
    for (auto* child : children) {
        delete child;
    }
    children.clear();
}

void CPUScrollArea::Draw(CPUDrawList* drawList) {
    if (!visible) return;
    
    // 绘制背景
    drawList->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), bgColor, 8.0f);
    
    // 设置裁剪区域
    // TODO: 实现裁剪功能
    
    // 绘制子组件（应用滚动偏移）
    for (auto* child : children) {
        ImVec2 childPos = child->GetPos();
        child->SetPos(ImVec2(childPos.x - scrollOffset.x, childPos.y - scrollOffset.y));
        child->Draw(drawList);
        child->SetPos(childPos); // 恢复原始位置
    }
    
    // 绘制滚动条
    if (contentSize.y > size.y) {
        float scrollbarWidth = 8.0f;
        float scrollbarHeight = (size.y / contentSize.y) * size.y;
        float scrollbarY = pos.y + (scrollOffset.y / contentSize.y) * size.y;
        
        drawList->AddRectFilled(
            ImVec2(pos.x + size.x - scrollbarWidth, scrollbarY),
            ImVec2(pos.x + size.x, scrollbarY + scrollbarHeight),
            scrollbarColor, 4.0f
        );
    }
}

bool CPUScrollArea::HandleTouch(const ImVec2& touchPos, bool isDown) {
    if (!visible || !enabled) return false;
    
    if (isDown) {
        if (IsHovered(touchPos) || isDragging) {
            if (!isDragging) {
                isDragging = true;
                dragStartPos = touchPos;
                scrollStartOffset = scrollOffset;
            } else {
                // 更新滚动偏移
                ImVec2 delta = ImVec2(touchPos.x - dragStartPos.x, touchPos.y - dragStartPos.y);
                scrollOffset = ImVec2(
                    scrollStartOffset.x - delta.x,
                    scrollStartOffset.y - delta.y
                );
                
                // 限制滚动范围
                scrollOffset.x = std::max(0.0f, std::min(scrollOffset.x, std::max(0.0f, contentSize.x - size.x)));
                scrollOffset.y = std::max(0.0f, std::min(scrollOffset.y, std::max(0.0f, contentSize.y - size.y)));
            }
            return true;
        }
    } else {
        isDragging = false;
    }
    
    // 处理子组件的触摸
    for (auto* child : children) {
        ImVec2 adjustedTouch = ImVec2(touchPos.x + scrollOffset.x, touchPos.y + scrollOffset.y);
        if (child->HandleTouch(adjustedTouch, isDown)) {
            return true;
        }
    }
    
    return IsHovered(touchPos);
}

// ========== CPUSeparator实现 ==========
CPUSeparator::CPUSeparator(bool horiz, ImU32 col)
    : color(col)
    , horizontal(horiz)
{
    size = horizontal ? ImVec2(200, 2) : ImVec2(2, 200);
}

void CPUSeparator::Draw(CPUDrawList* drawList) {
    if (!visible) return;
    
    if (horizontal) {
        drawList->AddLine(pos, ImVec2(pos.x + size.x, pos.y), color, 2.0f);
    } else {
        drawList->AddLine(pos, ImVec2(pos.x, pos.y + size.y), color, 2.0f);
    }
}

// ========== CPUProgressBar实现 ==========
CPUProgressBar::CPUProgressBar(float prog)
    : progress(prog)
    , bgColor(IM_COL32(40, 40, 45, 255))
    , fillColor(IM_COL32(50, 200, 100, 255))
    , textColor(IM_COL32_WHITE)
    , label("")
{
    size = ImVec2(200, 30);
}

void CPUProgressBar::SetColors(ImU32 bg, ImU32 fill, ImU32 text) {
    bgColor = bg;
    fillColor = fill;
    textColor = text;
}

void CPUProgressBar::Draw(CPUDrawList* drawList) {
    if (!visible) return;
    
    // 绘制背景
    drawList->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), bgColor, 4.0f);
    
    // 绘制进度填充
    float fillWidth = size.x * std::max(0.0f, std::min(1.0f, progress));
    drawList->AddRectFilled(pos, ImVec2(pos.x + fillWidth, pos.y + size.y), fillColor, 4.0f);
    
    // 绘制边框
    drawList->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), 
                     IM_COL32(120, 120, 120, 200), 4.0f, 0, 1.5f);
    
    // 绘制文本
    if (!label.empty()) {
        ImVec2 textPos = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);
        drawList->AddText(textPos, textColor, label.c_str());
    } else {
        char progressText[32];
        snprintf(progressText, sizeof(progressText), "%.0f%%", progress * 100.0f);
        ImVec2 textPos = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);
        drawList->AddText(textPos, textColor, progressText);
    }
}

// ========== CPUIconButton实现 ==========
CPUIconButton::CPUIconButton(const char* iconText)
    : icon(iconText)
    , normalColor(IM_COL32(60, 60, 65, 255))
    , hoverColor(IM_COL32(80, 80, 85, 255))
    , activeColor(IM_COL32(50, 120, 200, 255))
    , iconColor(IM_COL32_WHITE)
    , isHovered(false)
    , isPressed(false)
    , onClick(nullptr)
{
    size = ImVec2(50, 50);
}

void CPUIconButton::SetColors(ImU32 normal, ImU32 hover, ImU32 active, ImU32 iconCol) {
    normalColor = normal;
    hoverColor = hover;
    activeColor = active;
    iconColor = iconCol;
}

void CPUIconButton::Draw(CPUDrawList* drawList) {
    if (!visible) return;
    
    ImU32 bgColor = isPressed ? activeColor : (isHovered ? hoverColor : normalColor);
    
    // 绘制圆形背景
    ImVec2 center = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);
    float radius = std::min(size.x, size.y) * 0.4f;
    drawList->AddCircleFilled(center, radius, bgColor);
    drawList->AddCircle(center, radius, IM_COL32(120, 120, 120, 200), 0, 2.0f);
    
    // 绘制图标
    if (icon && icon[0] != '\0') {
        drawList->AddText(center, iconColor, icon);
    }
}

bool CPUIconButton::HandleTouch(const ImVec2& touchPos, bool isDown) {
    if (!visible || !enabled) return false;
    
    // 检查是否在圆形区域内
    ImVec2 center = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);
    float radius = std::min(size.x, size.y) * 0.4f;
    float dx = touchPos.x - center.x;
    float dy = touchPos.y - center.y;
    bool hovered = (dx*dx + dy*dy) <= (radius*radius);
    
    if (isDown && hovered) {
        isPressed = true;
        isHovered = true;
        return true;
    } else if (!isDown && isPressed && hovered) {
        isPressed = false;
        isHovered = false;
        if (onClick) onClick();
        return true;
    } else {
        isPressed = false;
        isHovered = hovered;
    }
    
    return hovered;
}

// ========== CPUInputBox实现 ==========
CPUInputBox::CPUInputBox(const std::string& lbl, std::string* val)
    : label(lbl)
    , value(val)
    , bgColor(IM_COL32(40, 40, 45, 255))
    , textColor(IM_COL32_WHITE)
    , borderColor(IM_COL32(80, 80, 85, 255))
    , isActive(false)
    , isHovered(false)
    , onChange(nullptr)
{
    size = ImVec2(200, 40);
}

void CPUInputBox::SetColors(ImU32 bg, ImU32 text, ImU32 border) {
    bgColor = bg;
    textColor = text;
    borderColor = border;
}

void CPUInputBox::Draw(CPUDrawList* drawList) {
    if (!visible || !value) return;
    
    // 绘制背景
    ImU32 activeBg = isActive ? IM_COL32(50, 50, 55, 255) : bgColor;
    drawList->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), activeBg, 4.0f);
    
    // 绘制边框
    ImU32 activeBorder = isActive ? IM_COL32(50, 120, 200, 255) : borderColor;
    drawList->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), activeBorder, 4.0f, 0, 2.0f);
    
    // 绘制标签
    ImVec2 labelPos = ImVec2(pos.x + 5, pos.y - 20);
    drawList->AddText(labelPos, textColor, label.c_str());
    
    // 绘制输入内容
    ImVec2 textPos = ImVec2(pos.x + 10, pos.y + size.y * 0.5f);
    drawList->AddText(textPos, textColor, value->c_str());
    
    // 如果激活，绘制光标
    if (isActive) {
        float cursorX = textPos.x + value->length() * 8; // 假设字符宽度为8
        drawList->AddLine(
            ImVec2(cursorX, textPos.y - 10),
            ImVec2(cursorX, textPos.y + 10),
            textColor, 2.0f
        );
    }
}

bool CPUInputBox::HandleTouch(const ImVec2& touchPos, bool isDown) {
    if (!visible || !enabled || !value) return false;
    
    bool hovered = IsHovered(touchPos);
    isHovered = hovered;
    
    if (isDown) {
        isActive = hovered;
        // TODO: 打开虚拟键盘进行输入
        return hovered;
    }
    
    return hovered;
}

// ========== CPUColorPicker实现 ==========
CPUColorPicker::CPUColorPicker(const std::string& lbl, float* col)
    : label(lbl)
    , color(col)
    , borderColor(IM_COL32(100, 100, 100, 255))
    , isExpanded(false)
    , onChange(nullptr)
{
    size = ImVec2(200, 40);
}

void CPUColorPicker::Draw(CPUDrawList* drawList) {
    if (!visible || !color) return;
    
    // 颜色预览框
    float previewSize = size.y * 0.8f;
    ImVec2 previewPos = ImVec2(pos.x, pos.y + (size.y - previewSize) * 0.5f);
    
    // 绘制颜色预览
    ImU32 previewColor = IM_COL32(
        (int)(color[0] * 255),
        (int)(color[1] * 255),
        (int)(color[2] * 255),
        (int)(color[3] * 255)
    );
    drawList->AddRectFilled(previewPos, 
                           ImVec2(previewPos.x + previewSize, previewPos.y + previewSize),
                           previewColor, 4.0f);
    
    // 绘制边框
    drawList->AddRect(previewPos, 
                     ImVec2(previewPos.x + previewSize, previewPos.y + previewSize),
                     borderColor, 4.0f, 0, 2.0f);
    
    // 绘制标签
    ImVec2 labelPos = ImVec2(previewPos.x + previewSize + 10, pos.y + size.y * 0.5f);
    drawList->AddText(labelPos, IM_COL32_WHITE, label.c_str());
    
    // TODO: 如果展开，绘制颜色选择器面板
}

bool CPUColorPicker::HandleTouch(const ImVec2& touchPos, bool isDown) {
    if (!visible || !enabled || !color) return false;
    
    if (isDown && IsHovered(touchPos)) {
        isExpanded = !isExpanded;
        // TODO: 打开颜色选择器面板
        return true;
    }
    
    return IsHovered(touchPos);
}

} // namespace CPURender

