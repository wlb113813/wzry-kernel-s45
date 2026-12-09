#ifndef CPU_UI_WIDGETS_H
#define CPU_UI_WIDGETS_H

#include "CPUDrawList.h"
#include "CPUWindow.h"
#include <string>
#include <vector>
#include <functional>

namespace CPURender {

// ========== UI组件基类 ==========
class CPUWidget {
protected:
    ImVec2 pos;
    ImVec2 size;
    bool visible;
    bool enabled;
    
public:
    CPUWidget() : pos(0,0), size(0,0), visible(true), enabled(true) {}
    virtual ~CPUWidget() {}
    
    virtual void Draw(CPUDrawList* drawList) = 0;
    virtual bool HandleTouch(const ImVec2& touchPos, bool isDown) = 0;
    
    void SetPos(const ImVec2& p) { pos = p; }
    void SetSize(const ImVec2& s) { size = s; }
    ImVec2 GetPos() const { return pos; }
    ImVec2 GetSize() const { return size; }
    
    bool IsHovered(const ImVec2& p) const {
        return p.x >= pos.x && p.x <= pos.x + size.x &&
               p.y >= pos.y && p.y <= pos.y + size.y;
    }
};

// ========== CPU按钮 ==========
class CPUButton : public CPUWidget {
private:
    std::string label;
    ImU32 normalColor;
    ImU32 hoverColor;
    ImU32 activeColor;
    ImU32 textColor;
    bool isHovered;
    bool isPressed;
    std::function<void()> onClick;
    
public:
    CPUButton(const std::string& text = "Button");
    
    void SetLabel(const std::string& text) { label = text; }
    void SetColors(ImU32 normal, ImU32 hover, ImU32 active, ImU32 text);
    void SetOnClick(std::function<void()> callback) { onClick = callback; }
    
    void Draw(CPUDrawList* drawList) override;
    bool HandleTouch(const ImVec2& touchPos, bool isDown) override;
};

// ========== CPU复选框 ==========
class CPUCheckbox : public CPUWidget {
private:
    std::string label;
    bool* value;
    ImU32 bgColor;
    ImU32 checkColor;
    ImU32 textColor;
    bool isHovered;
    std::function<void(bool)> onChange;
    
public:
    CPUCheckbox(const std::string& text = "Checkbox", bool* val = nullptr);
    
    void SetLabel(const std::string& text) { label = text; }
    void SetValue(bool* val) { value = val; }
    void SetColors(ImU32 bg, ImU32 check, ImU32 text);
    void SetOnChange(std::function<void(bool)> callback) { onChange = callback; }
    
    void Draw(CPUDrawList* drawList) override;
    bool HandleTouch(const ImVec2& touchPos, bool isDown) override;
};

// ========== CPU滑块 ==========
template<typename T>
class CPUSlider : public CPUWidget {
private:
    std::string label;
    T* value;
    T minValue;
    T maxValue;
    ImU32 bgColor;
    ImU32 fillColor;
    ImU32 grabColor;
    ImU32 textColor;
    bool isDragging;
    std::function<void(T)> onChange;
    
public:
    CPUSlider(const std::string& text = "Slider", T* val = nullptr, T min = 0, T max = 100);
    
    void SetLabel(const std::string& text) { label = text; }
    void SetValue(T* val) { value = val; }
    void SetRange(T min, T max) { minValue = min; maxValue = max; }
    void SetColors(ImU32 bg, ImU32 fill, ImU32 grab, ImU32 text);
    void SetOnChange(std::function<void(T)> callback) { onChange = callback; }
    
    void Draw(CPUDrawList* drawList) override;
    bool HandleTouch(const ImVec2& touchPos, bool isDown) override;
};

// ========== CPU标签页 ==========
class CPUTabBar : public CPUWidget {
private:
    std::vector<std::string> tabs;
    int* selectedTab;
    ImU32 normalColor;
    ImU32 activeColor;
    ImU32 hoverColor;
    ImU32 textColor;
    int hoveredTab;
    std::function<void(int)> onTabChange;
    
public:
    CPUTabBar(int* selected = nullptr);
    
    void AddTab(const std::string& name) { tabs.push_back(name); }
    void ClearTabs() { tabs.clear(); }
    void SetSelectedTab(int* selected) { selectedTab = selected; }
    void SetColors(ImU32 normal, ImU32 active, ImU32 hover, ImU32 text);
    void SetOnTabChange(std::function<void(int)> callback) { onTabChange = callback; }
    
    void Draw(CPUDrawList* drawList) override;
    bool HandleTouch(const ImVec2& touchPos, bool isDown) override;
};

// ========== CPU文本标签 ==========
class CPULabel : public CPUWidget {
private:
    std::string text;
    ImU32 textColor;
    bool centered;
    
public:
    CPULabel(const std::string& txt = "Label", ImU32 color = IM_COL32_WHITE);
    
    void SetText(const std::string& txt) { text = txt; }
    void SetColor(ImU32 color) { textColor = color; }
    void SetCentered(bool center) { centered = center; }
    
    void Draw(CPUDrawList* drawList) override;
    bool HandleTouch(const ImVec2& touchPos, bool isDown) override { return false; }
};

// ========== CPU滚动区域 ==========
class CPUScrollArea : public CPUWidget {
private:
    ImVec2 contentSize;
    ImVec2 scrollOffset;
    ImU32 bgColor;
    ImU32 scrollbarColor;
    bool isDragging;
    ImVec2 dragStartPos;
    ImVec2 scrollStartOffset;
    std::vector<CPUWidget*> children;
    
public:
    CPUScrollArea();
    ~CPUScrollArea();
    
    void SetContentSize(const ImVec2& size) { contentSize = size; }
    void SetScrollOffset(const ImVec2& offset) { scrollOffset = offset; }
    ImVec2 GetScrollOffset() const { return scrollOffset; }
    void AddChild(CPUWidget* widget) { children.push_back(widget); }
    void ClearChildren();
    
    void Draw(CPUDrawList* drawList) override;
    bool HandleTouch(const ImVec2& touchPos, bool isDown) override;
};

// ========== CPU分隔线 ==========
class CPUSeparator : public CPUWidget {
private:
    ImU32 color;
    bool horizontal;
    
public:
    CPUSeparator(bool horiz = true, ImU32 col = IM_COL32(100, 100, 100, 255));
    
    void SetColor(ImU32 col) { color = col; }
    void SetHorizontal(bool horiz) { horizontal = horiz; }
    
    void Draw(CPUDrawList* drawList) override;
    bool HandleTouch(const ImVec2& touchPos, bool isDown) override { return false; }
};

// ========== CPU进度条 ==========
class CPUProgressBar : public CPUWidget {
private:
    float progress; // 0.0 - 1.0
    ImU32 bgColor;
    ImU32 fillColor;
    ImU32 textColor;
    std::string label;
    
public:
    CPUProgressBar(float prog = 0.0f);
    
    void SetProgress(float prog) { progress = prog; }
    float GetProgress() const { return progress; }
    void SetLabel(const std::string& txt) { label = txt; }
    void SetColors(ImU32 bg, ImU32 fill, ImU32 text);
    
    void Draw(CPUDrawList* drawList) override;
    bool HandleTouch(const ImVec2& touchPos, bool isDown) override { return false; }
};

// ========== CPU图标按钮 ==========
class CPUIconButton : public CPUWidget {
private:
    const char* icon; // FontAwesome图标
    ImU32 normalColor;
    ImU32 hoverColor;
    ImU32 activeColor;
    ImU32 iconColor;
    bool isHovered;
    bool isPressed;
    std::function<void()> onClick;
    
public:
    CPUIconButton(const char* iconText = "");
    
    void SetIcon(const char* iconText) { icon = iconText; }
    void SetColors(ImU32 normal, ImU32 hover, ImU32 active, ImU32 iconCol);
    void SetOnClick(std::function<void()> callback) { onClick = callback; }
    
    void Draw(CPUDrawList* drawList) override;
    bool HandleTouch(const ImVec2& touchPos, bool isDown) override;
};

// ========== CPU输入框 ==========
class CPUInputBox : public CPUWidget {
private:
    std::string label;
    std::string* value;
    ImU32 bgColor;
    ImU32 textColor;
    ImU32 borderColor;
    bool isActive;
    bool isHovered;
    std::function<void(const std::string&)> onChange;
    
public:
    CPUInputBox(const std::string& lbl = "Input", std::string* val = nullptr);
    
    void SetLabel(const std::string& lbl) { label = lbl; }
    void SetValue(std::string* val) { value = val; }
    void SetColors(ImU32 bg, ImU32 text, ImU32 border);
    void SetOnChange(std::function<void(const std::string&)> callback) { onChange = callback; }
    
    void Draw(CPUDrawList* drawList) override;
    bool HandleTouch(const ImVec2& touchPos, bool isDown) override;
};

// ========== CPU颜色选择器 ==========
class CPUColorPicker : public CPUWidget {
private:
    std::string label;
    float* color; // RGBA数组[4]
    ImU32 borderColor;
    bool isExpanded;
    std::function<void(float*)> onChange;
    
public:
    CPUColorPicker(const std::string& lbl = "Color", float* col = nullptr);
    
    void SetLabel(const std::string& lbl) { label = lbl; }
    void SetColor(float* col) { color = col; }
    void SetOnChange(std::function<void(float*)> callback) { onChange = callback; }
    
    void Draw(CPUDrawList* drawList) override;
    bool HandleTouch(const ImVec2& touchPos, bool isDown) override;
};

} // namespace CPURender

#endif // CPU_UI_WIDGETS_H

