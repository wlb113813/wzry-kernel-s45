#pragma once
#include <imgui.h>
#include "imgui_internal.h"
#include <cmath>
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>

static bool DirectoryExistsSafe(const char* path)
{
    struct stat st {};
    return path != nullptr && stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static bool EnsureDirectorySafe(const char* path)
{
    if (path == nullptr || *path == '\0')
        return false;

    if (DirectoryExistsSafe(path))
        return true;

    if (mkdir(path, 0775) == 0)
        return true;

    return errno == EEXIST && DirectoryExistsSafe(path);
}

static bool FileExistsSafe(const char* path)
{
    return path != nullptr && access(path, F_OK) == 0;
}

static bool CommandExistsSafe(const char* command)
{
    if (command == nullptr || *command == '\0')
        return false;

    std::string shellCommand = "command -v ";
    shellCommand += command;
    shellCommand += " >/dev/null 2>&1";
    FILE* pipe = popen(shellCommand.c_str(), "r");
    if (pipe == nullptr)
        return false;

    const int rc = pclose(pipe);
    return rc == 0;
}

static void RemoveFileIfExistsSafe(const char* path)
{
    if (path == nullptr || *path == '\0')
        return;

    if (unlink(path) != 0 && errno != ENOENT)
    {
        std::cerr << "清理失败的录屏文件时出错, errno=" << errno << std::endl;
    }
}

static int TryRecordingBackendsSafe(const std::string& outputFile, int duration, std::string& backendName)
{
    const std::string durationText = std::to_string(duration);
    const std::string directCommand =
        "screenrecord --time-limit " + durationText + " \"" + outputFile + "\" >/dev/null 2>&1";
    const std::string absoluteCommand =
        "/system/bin/screenrecord --time-limit " + durationText + " \"" + outputFile + "\" >/dev/null 2>&1";
    const std::string rootAbsoluteCommand =
        "su -c '/system/bin/screenrecord --time-limit " + durationText + " \"" + outputFile + "\"' >/dev/null 2>&1";
    const std::string rootPathCommand =
        "su -c 'screenrecord --time-limit " + durationText + " \"" + outputFile + "\"' >/dev/null 2>&1";
    const std::string toyboxCommand =
        "toybox screenrecord --time-limit " + durationText + " \"" + outputFile + "\" >/dev/null 2>&1";
    const std::string rootToyboxCommand =
        "su -c 'toybox screenrecord --time-limit " + durationText + " \"" + outputFile + "\"' >/dev/null 2>&1";

    struct RecordingBackendCandidate
    {
        const char* name;
        const std::string* command;
    };

    const RecordingBackendCandidate backends[] = {
        {"系统录屏", &directCommand},
        {"绝对路径录屏", &absoluteCommand},
        {"Root 录屏", &rootAbsoluteCommand},
        {"Root PATH 录屏", &rootPathCommand},
        {"Toybox 录屏", &toyboxCommand},
        {"Root Toybox 录屏", &rootToyboxCommand},
    };

    int lastResult = -1;
    for (const auto& backend : backends)
    {
        lastResult = std::system(backend.command->c_str());
        if (lastResult == 0)
        {
            backendName = backend.name;
            return 0;
        }

        RemoveFileIfExistsSafe(outputFile.c_str());
    }

    backendName.clear();
    return lastResult;
}

bool ButtonTextColored(const ImVec4& col, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    ImGui::TextColoredV(col, fmt, args);
    va_end(args);
    return ImGui::IsItemClicked();
}

void AddCircleArc(const ImVec2& center, float radius, const ImVec2& radian, ImU32 col, int num_segments, float thickness)
{
    ImDrawList* draw_list = ImGui::GetForegroundDrawList();
    if ((col & IM_COL32_A_MASK) == 0 || radius <= 0.0f)
        return;
    draw_list->PathArcTo(center, radius, radian.x * IM_PI / 180, radian.y * IM_PI / 180, num_segments);
    draw_list->PathStroke(col, 0, thickness);
}

// 辅助函数：去除字符串两端空格（保持不变）
static std::string trim(const std::string& s)
{
    auto start = s.begin();
    while (start != s.end() && std::isspace(*start)) start++;
    auto end = s.end();
    do { end--; }
    while (std::distance(start, end) > 0 && std::isspace(*end));
    return std::string(start, end + 1);
}

void WriteConfigToIni(const std::string& filePath, const std::string& section, const std::string& value)
{
    // 创建目录（保持不变）
    size_t last_slash = filePath.find_last_of('/');
    if (last_slash != std::string::npos)
    {
        std::string dir_path = filePath.substr(0, last_slash);
        std::string mkdir_cmd = "mkdir -p " + dir_path;
        system(mkdir_cmd.c_str());
    }

    // 读取现有内容（保持不变）
    std::ifstream file(filePath);
    std::string line, updatedContent;
    while (getline(file, line)) updatedContent += line + "\n";
    file.close();

    // 逐行处理内容
    std::istringstream iss(updatedContent);
    std::string newContent;
    bool keyFound = false;

    while (getline(iss, line))
    {
        size_t eqPos = line.find('=');
        // 找到键值对且键匹配时，替换整行
        if (eqPos != std::string::npos && trim(line.substr(0, eqPos)) == section)
        {
            newContent += section + "=" + trim(value) + "\n";
            keyFound = true;
        }
        // 其他内容原样保留
        else
        {
            newContent += line + "\n";
        }
    }

    // 若未找到则追加新条目
    if (!keyFound)
    {
        newContent += section + "=" + trim(value) + "\n";
    }

    // 写入文件（保持不变）
    std::ofstream outFile(filePath, std::ios::trunc);
    if (outFile.is_open())
    {
        outFile << newContent;
        outFile.close();
    }
    else
    {
        std::cerr << "Unable to open file for writing." << std::endl;
    }
}

bool ReadConfigFromIni(const std::string& filePath, const std::string& section, std::string& value)
{
    std::ifstream file(filePath);
    if (!file.is_open()) return false;

    std::string line;
    while (getline(file, line))
    {
        size_t eqPos = line.find('=');
        if (eqPos != std::string::npos)
        {
            std::string key = trim(line.substr(0, eqPos));
            if (key == section)
            {
                value = trim(line.substr(eqPos + 1));
                return true;
            }
        }
    }
    return false;
}

template <typename T>
inline bool SliderType(const char* label, T* v, T v_min, T v_max, const char* format = nullptr)
{
    static_assert(std::is_same_v<T, int> || std::is_same_v<T, float>,
                  "Only int and float types are supported");

    bool modified = false;
    const T step = std::is_same_v<T, int> ? 1 : 1.0f;

    ImGui::PushID(label);

    // 计算统一按钮宽度
    const float button_width = ImGui::CalcTextSize("-+").x // 取最长符号
                             + ImGui::GetStyle().FramePadding.x * 4;

    // 减号按钮
    ImGui::PushButtonRepeat(true);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX()); // 清除可能的对齐偏移
    if (ImGui::Button("-", ImVec2(button_width, 0))) {
        *v = std::clamp(*v - step, v_min, v_max);
        modified = true;
    }
    ImGui::SameLine();

    // 加号按钮
    if (ImGui::Button("+", ImVec2(button_width, 0))) {
        *v = std::clamp(*v + step, v_min, v_max);
        modified = true;
    }
    ImGui::PopButtonRepeat();
    ImGui::SameLine();

    // 滑动条（动态计算可用宽度）
    const float label_width = ImGui::CalcTextSize(label).x;
    const float slider_width = ImGui::GetContentRegionAvail().x
                             - label_width
                             - ImGui::GetStyle().ItemSpacing.x * 1;

    ImGui::PushItemWidth(slider_width);
    if constexpr (std::is_same_v<T, int>) {
        if (ImGui::SliderInt("##slider", v, v_min, v_max, format))
            modified = true;
    } else {
        if (ImGui::SliderFloat("##slider", v, v_min, v_max, format))
            modified = true;
    }
    ImGui::PopItemWidth();
    ImGui::SameLine();

    // 标签显示
    ImGui::TextUnformatted(label);

    ImGui::PopID();

    return modified;
}

void startRecording(std::atomic<bool>& isRecording, std::atomic<int>& recordingTimeElapsed, int duration)
{
    isRecording.store(true);

    recordingTimeElapsed.store(0);
    // 判断文件夹是否存在，不存在则创建
    std::string path = "/storage/emulated/0/录制文件/";
    if (!std::filesystem::exists(path))
    {
        std::filesystem::create_directory(path);
    }
    int fileIndex = 1;
    std::string fileName = "/storage/emulated/0/录制文件/录屏" + std::to_string(fileIndex) + ".mp4";
    while (std::filesystem::exists(fileName))
    {
        fileIndex++;
        fileName = "/storage/emulated/0/录制文件/录屏" + std::to_string(fileIndex) + ".mp4";
    }
    std::string command = "screenrecord --time-limit " + std::to_string(duration) + " /storage/emulated/0/录制文件/录屏" + std::to_string(fileIndex) + ".mp4";
    int result = system(command.c_str());
    if (result != 0)
    {
        std::cerr << "录制失败，请检查screenrecord命令是否可用。" << std::endl;
        isRecording.store(false);
    }
}

// 停止录制的函数
void stopRecording(std::atomic<bool>& isRecording)
{
    system("pkill -l SIGINT screenrecord");
    isRecording.store(false);
}

// 开始截屏的函数
void takeScreenshot(std::atomic<bool>& isScreenshotting)
{
    isScreenshotting.store(true);
    // 生成文件名，使用计数器确保文件名唯一
    std::string path = "/storage/emulated/0/录制文件/";
    if (!std::filesystem::exists(path))
    {
        std::filesystem::create_directory(path);
    }
    int index = 1;
    std::string filename = "/storage/emulated/0/录制文件/截屏" + std::to_string(index) + ".png";
    while (std::filesystem::exists(filename))
    {
        index++;
        filename = "/storage/emulated/0/录制文件/截屏" + std::to_string(index) + ".png";
    }
    // 执行screencap命令
    std::string command = "screencap -p " + filename;
    int result = system(command.c_str());
    if (result != 0)
    {
        std::cerr << "截屏失败，请检查screencap命令是否可用。" << std::endl;
    }
    else
    {
        std::cout << "截屏成功，图片保存在: " << filename << std::endl;
    }
    isScreenshotting.store(false);
}

inline void startRecordingSafe(std::atomic<bool>& isRecording, std::atomic<int>& recordingTimeElapsed, int duration)
{
    isRecording.store(true);
    recordingTimeElapsed.store(0);

    try
    {
        constexpr const char* kRecordDir = "/storage/emulated/0/录制文件";
        constexpr int kMaxRecordFiles = 9999;

        if (!EnsureDirectorySafe(kRecordDir))
        {
            std::cerr << "录制失败: 无法创建录屏目录, errno=" << errno << std::endl;
            isRecording.store(false);
            return;
        }

        const int safeDuration = duration > 0 ? duration : 1;
        std::string outputFile;
        char candidatePath[PATH_MAX] {};
        for (int fileIndex = 1; fileIndex <= kMaxRecordFiles; ++fileIndex)
        {
            std::snprintf(candidatePath, sizeof(candidatePath), "%s/录屏%d.mp4", kRecordDir, fileIndex);
            if (!FileExistsSafe(candidatePath))
            {
                outputFile = candidatePath;
                break;
            }
        }

        if (outputFile.empty())
        {
            std::cerr << "录制失败: 录屏文件数量已达上限。" << std::endl;
            isRecording.store(false);
            return;
        }

        std::string command = "screenrecord --time-limit ";
        command += std::to_string(safeDuration);
        command += " \"";
        command += outputFile;
        command += "\" >/dev/null 2>&1";

        std::string backendName;
        const int result = TryRecordingBackendsSafe(outputFile, safeDuration, backendName);
        if (result != 0)
        {
            std::cerr << "录制失败: 所有录屏后端都不可用, code=" << result << std::endl;
        }
        else if (!backendName.empty())
        {
            std::cout << "录制成功, 使用后端: " << backendName << std::endl;
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "录制失败: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << "录制失败: 发生未知异常。" << std::endl;
    }

    isRecording.store(false);
}

inline void stopRecordingSafe(std::atomic<bool>& isRecording)
{
    std::system("pkill -2 screenrecord >/dev/null 2>&1 || killall -2 screenrecord >/dev/null 2>&1 || kill -2 $(pidof screenrecord) >/dev/null 2>&1");
    isRecording.store(false);
}

inline void takeScreenshotSafe(std::atomic<bool>& isScreenshotting)
{
    isScreenshotting.store(true);

    try
    {
        constexpr const char* kCaptureDir = "/storage/emulated/0/录制文件";
        constexpr int kMaxCaptureFiles = 9999;

        if (!CommandExistsSafe("screencap"))
        {
            std::cerr << "截图失败: 当前设备不支持 screencap 命令。" << std::endl;
            isScreenshotting.store(false);
            return;
        }

        if (!EnsureDirectorySafe(kCaptureDir))
        {
            std::cerr << "截图失败: 无法创建截图目录, errno=" << errno << std::endl;
            isScreenshotting.store(false);
            return;
        }

        std::string filename;
        char candidatePath[PATH_MAX] {};
        for (int index = 1; index <= kMaxCaptureFiles; ++index)
        {
            std::snprintf(candidatePath, sizeof(candidatePath), "%s/截屏%d.png", kCaptureDir, index);
            if (!FileExistsSafe(candidatePath))
            {
                filename = candidatePath;
                break;
            }
        }

        if (filename.empty())
        {
            std::cerr << "截图失败: 截图文件数量已达上限。" << std::endl;
            isScreenshotting.store(false);
            return;
        }

        std::string command = "screencap -p \"";
        command += filename;
        command += "\" >/dev/null 2>&1";

        const int result = std::system(command.c_str());
        if (result != 0)
        {
            std::cerr << "截图失败: screencap 执行异常, code=" << result << std::endl;
        }
        else
        {
            std::cout << "截图成功, 图片保存在: " << filename << std::endl;
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "截图失败: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << "截图失败: 发生未知异常。" << std::endl;
    }

    isScreenshotting.store(false);
}

bool ToggleButton(const char* str_id, bool* v)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems)
        return false;

    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const float available_width = ImGui::GetContentRegionAvail().x;

    // 文字尺寸计算
    const ImVec2 label_size = ImGui::CalcTextSize(str_id);

    // 开关尺寸参数
    const float height = ImGui::GetFrameHeight();
    const float width = height * 2.0f;
    const float radius = height * 0.50f;

    // 分离交互区域和可视区域
    const ImVec2 pos = window->DC.CursorPos;
    const ImVec2 toggle_pos(IM_ROUND(pos.x + available_width - width), IM_ROUND(pos.y)); // 关键修改1：像素对齐
    const ImRect toggle_bb(toggle_pos, ImVec2(toggle_pos.x + width, toggle_pos.y + height));

    ImGui::ItemSize(toggle_bb);
    const ImGuiID id = ImGui::GetID(str_id);
    if (!ImGui::ItemAdd(toggle_bb, id))
        return false;

    // 核心修复：使用Imgui原生点击检测
    bool pressed = ImGui::ButtonBehavior(toggle_bb, id, nullptr, nullptr, ImGuiButtonFlags_None);
    if (pressed)
    {
        *v = !(*v);
    }

    // 绘制文字标签
    if (label_size.x > 0.0f)
    {
        const ImVec2 label_pos(
            IM_ROUND(pos.x), // 关键修改2：X轴对齐
            IM_ROUND(pos.y + (height - label_size.y) * 0.5f) // Y轴对齐
        );
        ImGui::RenderText(label_pos, str_id);
    }

    // 防闪烁动画处理 --------------------------------------------------------
    float t = *v ? 1.0f : 0.0f;
    const float ANIM_SPEED = 0.08f;
    const float ANIM_EPSILON = 0.001f; // 新增精度控制

    if (g.LastActiveId == id)
    {
        float t_anim = ImSaturate(g.LastActiveIdTimer / ANIM_SPEED);
        t = *v ? t_anim : (1.0f - t_anim);

        // 关键修改3：动画结束强制对齐
        if (g.LastActiveIdTimer >= (ANIM_SPEED - ANIM_EPSILON))
        {
            t = *v ? 1.0f : 0.0f;
            g.LastActiveIdTimer = ANIM_SPEED; // 锁定计时器
        }
    }

    // 颜色计算 ----------------------------------------------------------
    ImU32 col_bg = ImGui::GetColorU32(ImLerp(
        ImVec4(0.78f, 0.78f, 0.78f, 1.0f),
        ImVec4(0.26f, 0.56f, 0.83f, 1.0f),
        t));

    // 防闪烁滑块计算 -----------------------------------------------------
    const float slider_min = IM_ROUND(toggle_pos.x + radius);
    const float slider_max = IM_ROUND(toggle_pos.x + width - radius);
    const float slider_x = ImClamp(
        IM_ROUND(ImLerp(slider_min, slider_max, t)),
        slider_min,
        slider_max);

    // 关键修改4：抗闪烁半径处理
    const float slider_radius = IM_ROUND(radius - 1.5f);
    const float final_radius = (slider_radius < 1.0f) ? 1.0f : slider_radius;

    // 绘制开关
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    // 先绘制背景
    draw_list->AddRectFilled(
        toggle_pos,
        ImVec2(toggle_pos.x + width, toggle_pos.y + height),
        col_bg,
        height * 0.5f);

    // 再绘制滑块
    draw_list->AddCircleFilled(
        ImVec2(slider_x, IM_ROUND(toggle_pos.y + radius)), // 关键修改5：Y轴对齐
        final_radius,
        IM_COL32(255, 255, 255, 255));

    return pressed;
}

bool ToggleButton2(const char* str_id, bool* v)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems)
        return false;

    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = ImGui::GetID(str_id);

    // 核心参数计算 -----------------------------------------------------------
    const float font_size = ImGui::GetFontSize();
    const ImVec2 frame_padding = style.FramePadding;

    // 核心高度 = 文字高度 + 垂直FramePadding
    const float base_height = font_size + frame_padding.y * 2.0f;
    const float switch_height = base_height;
    const float switch_width = base_height * 2.0f;
    const float radius = base_height * 0.5f;

    // 文字尺寸计算
    const ImVec2 label_size = ImGui::CalcTextSize(str_id);

    // 总宽度 = 标签宽度 + 间距 + 开关宽度 + 水平FramePadding
    const float total_width = label_size.x + style.ItemInnerSpacing.x + switch_width + frame_padding.x * 2.0f;

    // 总高度 = 开关高度 + 垂直FramePadding扩展
    const float total_height = switch_height + frame_padding.y * 0.5f;

    // 布局计算 ---------------------------------------------------------------
    const ImVec2 pos = window->DC.CursorPos;
    const ImRect total_bb(pos, ImVec2(pos.x + total_width, pos.y + total_height));
    ImGui::ItemSize(total_bb);
    if (!ImGui::ItemAdd(total_bb, id))
        return false;

    // 交互处理 ---------------------------------------------------------------
    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(total_bb, id, &hovered, &held);
    if (pressed)
        *v = !(*v);

    // 视觉效果计算 -----------------------------------------------------------
    float t = *v ? 1.0f : 0.0f;
    const float ANIM_SPEED = 0.08f;
    if (g.LastActiveId == id)
    {
        float t_anim = ImSaturate(g.LastActiveIdTimer / ANIM_SPEED);
        t = *v ? t_anim : (1.0f - t_anim);
    }
    else
    {
        // 确保动画结束时完全对齐
        t = *v ? 1.0f : 0.0f;
    }

    // 颜色插值算法
    const ImVec4 col_active = ImVec4(0.26f, 0.56f, 0.83f, 1.0f); // 激活颜色
    const ImVec4 col_inactive = ImVec4(0.78f, 0.78f, 0.78f, 1.0f); // 未激活颜色
    ImU32 bg_color = ImGui::GetColorU32(ImLerp(col_inactive, col_active, t));

    // 渲染流水线 -------------------------------------------------------------
    ImDrawList* draw_list = window->DrawList;

    // 渲染标签 (左侧)
    if (label_size.x > 0.0f)
    {
        const ImVec2 label_pos(
            pos.x + frame_padding.x,
            pos.y + (total_height - label_size.y) * 0.5f // 动态垂直居中
        );
        ImGui::RenderText(label_pos, str_id);
    }

    // 计算开关位置 (右侧)
    const ImVec2 switch_min(
        pos.x + label_size.x + style.ItemInnerSpacing.x + frame_padding.x,
        pos.y + frame_padding.y * 0.25f);
    const ImVec2 switch_max(
        switch_min.x + switch_width,
        switch_min.y + switch_height);

    // 绘制背景区域
    draw_list->AddRectFilled(
        switch_min,
        switch_max,
        bg_color,
        switch_height * 0.5f // 圆角半径
    );

    // 修改2：像素对齐的滑块位置计算
    const float slider_x = ImLerp(
        switch_min.x + radius,
        switch_max.x - radius,
        t);

    // 使用四舍五入确保像素对齐
    const ImVec2 slider_center(
        IM_ROUND(slider_x),
        IM_ROUND(switch_min.y + switch_height * 0.5f));

    // 修改3：整数半径计算
    const float slider_radius = IM_ROUND(radius - 1.5f);

    draw_list->AddCircleFilled(
        slider_center,
        slider_radius,
        IM_COL32(255, 255, 255, 255));

    return pressed;
}
