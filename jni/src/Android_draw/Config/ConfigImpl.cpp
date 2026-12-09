#include "../Confing.h"
#include "../RuntimePaths.h"
#include <vector>
#include <unordered_map>
#include "../../include/Android_touch/VectorStruct.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <regex>
#include <string>
#include <cmath>
#include <cstdlib>
#include <cstring>

// 定义外部变量
int FPS = 200;
bool LoadTouch = false;
bool ProtStart = false;
char kami[40] = {0};
bool permeate_record = false;
bool permeate_record_ini = false;
int Drivermodel = 0;
bool Volume = false; //true为没验证,false为有验证
int ControlType = 1; // 默认音量控制

// 定义全局变量
float MoveX = 600, MoveY = 600;
float MovePos = 88;
Config config;
touch Touchobj;
FlyTouchobj Fly;
CardCDObj CardCD;
Aimobj Aim;

namespace {

// 每次解析主配置前恢复默认，缺失键不再继承本进程上一次加载后的状态。
void resetMainConfigDefaults() {
    config = Config{};
    FPS = 200;
    LoadTouch = false;
    permeate_record = false;
    Drivermodel = 0;
    Volume = false;
    ControlType = 1;
    std::memset(kami, 0, sizeof(kami));
    Touchobj = touch{};
    Fly = FlyTouchobj{};
    CardCD = CardCDObj{};
    Aim = Aimobj{};
}

} // namespace

// 新增函数：清除指定键的值
void clearConfigValue(const std::string& targetKey) {
    runtime_paths::EnsureRuntimeDirectories();

    // 读取配置文件内容到内存
    std::ifstream inFile(runtime_paths::MainConfigFile());
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(inFile, line)) {
        // 如果找到目标键，清空其值（替换为空格）
        if (line.find(targetKey) != std::string::npos) {
            line = targetKey + " "; // 清空值部分，保留键
        }
        lines.push_back(line);
    }
    inFile.close();

    // 写回修改后的内容
    std::ofstream outFile(runtime_paths::MainConfigFile());
    for (const auto& l : lines) {
        outFile << l << "\n";
    }
    outFile.close();

    // 重新加载配置以应用默认值
    loadConfig();
}

void loadConfig() {
    runtime_paths::EnsureRuntimeDirectories();

    resetMainConfigDefaults();

    std::ifstream configFile(runtime_paths::MainConfigFile());
    if (!configFile.is_open()) {
        saveConfig();
        return;
    }

    std::string line;
    while (std::getline(configFile, line)) {

        parseConfig(line, "# 血量[头像] == ", config.Pattern);
        parseConfig(line, "# 射线[实体] == ", config.Ray);
        parseConfig(line, "# 方框[实体] == ", config.Box);
        parseConfig(line, "# 实体[头像] == ", config.Entity);
        parseConfig(line, "# 回城[绘制] == ", config.Home);
        parseConfig(line, "# 技能[实体] == ", config.Skill);
        parseConfig(line, "# 技能[次数] == ", config.SkillTimes);
        parseConfig(line, "# 技能[视野] == ", config.Physicalskills);        
        parseConfig(line, "# 实体技能[样式] == ", config.SkillStyle);
        parseConfig(line, "# 面板[绘制] == ", config.Panel);
        parseConfig(line, "# 兵线[绘制] == ", config.Bing);
        parseConfig(line, "# 野怪[绘制] == ", config.Creeps);
        parseConfig(line, "# 野怪[血量]地图 == ", config.CreepsMap);
        parseConfig(line, "# 野怪[实体] == ", config.Wildentity);
        parseConfig(line, "# 野怪[圆点] == ", config.WildMinimapDot);
        parseConfig(line, "# 后羿大鸟[绘制] == ", config.DrawBird);
        parseConfig(line, "# 录屏[开关] == ", permeate_record);
        parseConfig(line, "# 模拟[触摸] == ", LoadTouch);
        parseConfig(line, "# 自动[斩杀] == ", config.behead);
        parseConfig(line, "# 斩杀[位置] == ", config.behPos);
        parseConfig(line, "# 斩杀[范围] == ", config.Displayrange);
        parseConfig(line, "# 自动[惩戒] == ", config.Wildiscipline);
        parseConfig(line, "# 惩戒[位置] == ", config.Wildisciplinepos);
        parseConfig(line, "# 惩戒[范围] == ", config.Wildisciplineange);
        parseConfig(line, "# 露视野[惩戒] == ", config.WildisciplinePeople);
        parseConfig(line, "# 自动[净化] == ", config.purification);
        parseConfig(line, "# 净化[位置] == ", config.purificationpos);
        parseConfig(line, "# 净化[范围] == ", config.purificationange);
        parseConfig(line, "# 视野暴露[开关] == ", config.Visionexposure);
        //parseConfig(line, "# 自瞄[开关] == ", Aim.Start);
        parseConfig(line, "# 自瞄[范围] == ", Aim.scope);
        parseConfig(line, "# 自瞄[距离] == ", Aim.distance);
        parseConfig(line, "# 视野[判断] == ", Aim.vision);
        parseConfig(line, "# 自瞄[角度] == ", Aim.angle);
        parseConfig(line, "# 自瞄[类型] == ", Aim.mode);
        parseConfig(line, "# 自瞄[平滑] == ", Aim.Smoothness);
        parseConfig(line, "# 自瞄[优化] == ", Aim.Enable);

        parseConfig(line, "# 子弹[速度] == ", Aim.Bulletspeed);
        parseConfig(line, "# 目标[类型] == ", Aim.select_mode);
        //parseConfig(line, "# 显示[目标] == ", Aim.Showtarget);
        parseConfig(line, "# 双指[触发] == ", Aim.trigger);
        parseConfig(line, "# 充电[方向] == ", Aim.Leftport);
        parseConfig(line, "# 预判[幅度] == ", Aim.Predictionsed);

        parseConfig(line, "# 精确索敌[一技能] == ", Aim.enableSkill1);
        parseConfig(line, "# 精确索敌[二技能] == ", Aim.enableSkill2);
        parseConfig(line, "# 精确索敌[三技能] == ", Aim.enableSkill3);

        parseConfig(line, "# 自动[识别] == ", Aim.aimAutoDetect);
        parseConfig(line, "# 触发[位置X] == ", Aim.TriggerpositionX);
        parseConfig(line, "# 触发[位置Y] == ", Aim.TriggerpositionY);
        parseConfig(line, "# 触发[大小] == ", Aim.TriggerSize);
        
        parseConfig(line, "# 自动[飞雷神] == ", config.fly);        
        parseConfig(line, "# 飞雷神[位置] == ", config.Flypos);
        
        parseConfig(line, "# 头像[大小] == ", config.Txsize);
        parseConfig(line, "# 地图[左右] == ", config.Txabout);
        parseConfig(line, "# 地图[上下] == ", config.Txupdown);
        parseConfig(line, "# 地图[方框] == ", config.MinimapBox);
        parseConfig(line, "# 地图[限制] == ", config.MinimapClamp);
        parseConfig(line, "# 地图[左边界] == ", config.MinimapClampLeft);
        parseConfig(line, "# 地图[上边界] == ", config.MinimapClampTop);
        parseConfig(line, "# 地图[右边界] == ", config.MinimapClampRight);
        parseConfig(line, "# 地图[下边界] == ", config.MinimapClampBottom);
        parseConfig(line, "# 方框[左边微调] == ", config.MinimapBoxLeft);
        parseConfig(line, "# 方框[上边微调] == ", config.MinimapBoxTop);
        parseConfig(line, "# 方框[右边微调] == ", config.MinimapBoxRight);
        parseConfig(line, "# 方框[下边微调] == ", config.MinimapBoxBottom);
        parseConfig(line, "# 面板[左右] == ", config.Mbabout);
        parseConfig(line, "# 面板[上下] == ", config.Mbupdown);
        parseConfig(line, "# 实体[左右] == ", config.EntityX);
        parseConfig(line, "# 实体[上下] == ", config.EntityY);
        parseConfig(line, "# 相机[高度] == ", config.God);
        parseConfig(line, "# 射线[距离] == ", config.RayDistance);
        parseConfig(line, "# 射线[粗细] == ", config.Raythickness);
        parseConfig(line, "# 暴露[上下] == ", config.exposedY);
        
        parseConfig(line, "# 斩杀位置X == ", Touchobj.beheadX);
        parseConfig(line, "# 斩杀位置Y == ", Touchobj.beheadY);
        
        parseConfig(line, "# 惩戒位置X == ", Touchobj.PunishmentX);
        parseConfig(line, "# 惩戒位置Y == ", Touchobj.PunishmentY);
        
        parseConfig(line, "# 净化位置X == ", Touchobj.purificationX);
        parseConfig(line, "# 净化位置Y == ", Touchobj.purificationY);

        // 瑶自动脱盾功能配置
        parseConfig(line, "# 瑶自动脱盾 == ", config.yaoShieldBreak);
        parseConfig(line, "# 瑶脱盾位置 == ", config.yaoShieldBreakPos);
        parseConfig(line, "# 瑶脱盾位置X == ", config.yaoShieldBreakX);
        parseConfig(line, "# 瑶脱盾位置Y == ", config.yaoShieldBreakY);
        parseConfig(line, "# 瑶脱盾阈值 == ", config.yaoShieldBreakThreshold);
        
        parseConfig(line, "# 典韦一技能解控位置X == ", Touchobj.典韦解控一技能X);
        parseConfig(line, "# 典韦一技能解控位置Y == ", Touchobj.典韦解控一技能Y);
        parseConfig(line, "# 典韦三技能解控位置X == ", Touchobj.典韦解控三技能X);
        parseConfig(line, "# 典韦三技能解控位置Y == ", Touchobj.典韦解控三技能Y);
        parseConfig(line, "# 卡CD位置X == ", Touchobj.cardCDX);
        parseConfig(line, "# 卡CD位置Y == ", Touchobj.cardCDY);
        parseConfig(line, "# 卡CD触发区域X == ", CardCD.X);
        parseConfig(line, "# 卡CD触发区域Y == ", CardCD.Y);
        parseConfig(line, "# 卡CD触发区域大小 == ", CardCD.size);
        parseConfig(line, "# 卡CD触发延迟 == ", config.cardCDTrigDelay);
        parseConfig(line, "# 卡CD重复次数 == ", config.cardCDRepeatCount);
        
        parseConfig(line, "# 自动[卡CD] == 开", config.cardCD, true);
        parseConfig(line, "# 自动[卡CD] == 关", config.cardCD, false);
        parseConfig(line, "# 卡CD[位置] == 开", config.cardCDpos, true);
        parseConfig(line, "# 卡CD[位置] == 关", config.cardCDpos, false);
        
        parseConfig(line, "# 斩杀距离 == ", config.Killdistance);
        parseConfig(line, "# 斩杀血量比例 == ", config.KillBloodRatio);
        parseConfig(line, "# 惩戒距离 == ", config.Punishment);
        parseConfig(line, "# 惩戒速度倍率 == ", config.PunishmentSpeed);
        parseConfig(line, "# 净化距离 == ", config.purdistance);
        
        
        parseConfig(line, "# 飞雷神延迟 == ", config.FlyDelay);
        parseConfig(line, "# 飞雷神位置X == ", Touchobj.flyX);
        parseConfig(line, "# 飞雷神位置Y == ", Touchobj.flyY);
        parseConfig(line, "# 飞雷神[坐标X] == ", Fly.X);
        parseConfig(line, "# 飞雷神[坐标Y] == ", Fly.Y);
        parseConfig(line, "# 飞雷神[触发区域大小] == ", Fly.size);
        parseConfig(line, "# 飞雷神[二技能X] == ", Touchobj.Space2X);
        parseConfig(line, "# 飞雷神[二技能Y] == ", Touchobj.Space2Y);
        
        
        parseConfig(line, "# 地图[缩放] == ", config.mapinterval);
        parseConfig(line, "# 野怪[缩放] == ", config.WildScale);
        parseConfig(line, "# 兵线[缩放] == ", config.TroopScale);
        parseConfig(line, "# 血量[样式] == ", config.BloodBarStyle);
        parseConfig(line, "# 方框[判断] == ", config.Boxjudgment);
        parseConfig(line, "# 面板[样式] == ", config.Panelstyle);
        parseConfig(line, "# 暴露[样式] == ", config.exposedstyle);
        parseConfig(line, "# 兵线[实体] == ", config.TroopEntity);
        parseConfig(line, "# 野怪[实体] == ", config.Wildentity);
        parseConfig(line, "# 野怪[圆点] == ", config.WildMinimapDot);
        parseConfig(line, "# 实体[判断] == ", config.Entityjudgment);
        parseConfig(line, "# 小地图[判断] == ", config.MinimapEntityjudgment);
        parseConfig(line, "# 刷新[帧率] == ", FPS);
        parseConfig(line, "# 显示一技能 == ", config.ShowSkill1);
        parseConfig(line, "# 显示二技能 == ", config.ShowSkill2);
        parseConfig(line, "# 显示三技能 == ", config.ShowSkill3);
        parseConfig(line, "# 驱动[类型] == ", Drivermodel);
        parseConfig(line, "# 版本[控制] == ", config.版本控制);
        parseConfig(line, "# 控制[类型] == ", ControlType);
        parseConfig(line, "# 模块[获取方式] == ", config.模块获取方式);
        parseConfig(line, "# 多线程[自瞄] == ", config.多线程自瞄);
        parseConfig(line, "# UI[主题] == ", config.ui_theme);
        parseConfig(line, "# 上传[模式] == ", config.upload_mode);
        parseConfig(line, "# 触控[采样率] == ", config.touch_sample_rate);
        parseConfig(line, "# 触控[限制开关] == ", config.touch_rate_limit_enable);
        parseConfig(line, "# 触控[自适应] == ", config.touch_adaptive_mode);
        parseConfig(line, "# 触控[自适应阈值] == ", config.touch_adaptive_threshold);
        parseConfig(line, "# 触控[插值开关] == ", config.touch_interpolation_enable);
        parseConfig(line, "# 触控[缓冲区大小] == ", config.touch_buffer_size);
        parseConfig(line, "# 自定义[颜色开关] == ", config.use_custom_colors);
        
        // 自定义颜色配置解析
        parseColorConfig(line, "# 窗口[背景色] == ", config.window_bg_color);
        parseColorConfig(line, "# 子窗口[背景色] == ", config.child_bg_color);
        parseColorConfig(line, "# 弹窗[背景色] == ", config.popup_bg_color);
        parseColorConfig(line, "# 边框[颜色] == ", config.border_color);
        parseColorConfig(line, "# 标题[背景色] == ", config.title_bg_color);
        parseColorConfig(line, "# 标题[活动背景色] == ", config.title_bg_active_color);
        parseColorConfig(line, "# 标题[折叠背景色] == ", config.title_bg_collapsed_color);
        parseColorConfig(line, "# 按钮[颜色] == ", config.button_color);
        parseColorConfig(line, "# 按钮[悬停颜色] == ", config.button_hovered_color);
        parseColorConfig(line, "# 按钮[按下颜色] == ", config.button_active_color);
        parseColorConfig(line, "# 文本[颜色] == ", config.text_color);
        parseColorConfig(line, "# 文本[禁用颜色] == ", config.text_disabled_color);
        parseColorConfig(line, "# 框架[背景色] == ", config.frame_bg_color);
        parseColorConfig(line, "# 框架[悬停背景色] == ", config.frame_bg_hovered_color);
        parseColorConfig(line, "# 框架[活动背景色] == ", config.frame_bg_active_color);
        parseColorConfig(line, "# 标签页[颜色] == ", config.tab_color);
        parseColorConfig(line, "# 标签页[悬停颜色] == ", config.tab_hovered_color);
        parseColorConfig(line, "# 标签页[活动颜色] == ", config.tab_active_color);
        parseColorConfig(line, "# 标签页[未聚焦颜色] == ", config.tab_unfocused_color);
        parseColorConfig(line, "# 标签页[未聚焦活动颜色] == ", config.tab_unfocused_active_color);
        parseColorConfig(line, "# 滚动条[背景色] == ", config.scrollbar_bg_color);
        parseColorConfig(line, "# 滚动条[把手颜色] == ", config.scrollbar_grab_color);
        parseColorConfig(line, "# 滚动条[把手悬停颜色] == ", config.scrollbar_grab_hovered_color);
        parseColorConfig(line, "# 滚动条[把手活动颜色] == ", config.scrollbar_grab_active_color);
        parseColorConfig(line, "# 勾选[标记颜色] == ", config.check_mark_color);
        parseColorConfig(line, "# 滑块[把手颜色] == ", config.slider_grab_color);
        parseColorConfig(line, "# 滑块[把手活动颜色] == ", config.slider_grab_active_color);
        parseColorConfig(line, "# 头部[颜色] == ", config.header_color);
        parseColorConfig(line, "# 头部[悬停颜色] == ", config.header_hovered_color);
        parseColorConfig(line, "# 头部[活动颜色] == ", config.header_active_color);
        parseColorConfig(line, "# 分隔符[颜色] == ", config.separator_color);
        parseColorConfig(line, "# 分隔符[悬停颜色] == ", config.separator_hovered_color);
        parseColorConfig(line, "# 分隔符[活动颜色] == ", config.separator_active_color);
        
        parseConfig(line, "# 血量[暴露] = R: ", config.color1);
        parseConfig(line, "# 血量[安全] = R: ", config.color2);
        parseConfig(line, "# 射线[射线] = R: ", config.color3);
        parseConfig(line, "# 方框[方框] = R: ", config.color4);
        parseConfig(line, "# 实体[大招] = R: ", config.color5);
        parseConfig(line, "# 实体[技能] = R: ", config.color6);
        parseConfig(line, "# 兵线[圆点] = R: ", config.color7);
        parseConfig(line, "# 野怪[圆点] = R: ", config.color8);
        parseConfig(line, "# 野怪[血量] = R: ", config.color9);
        parseConfig(line, "# 野怪[陷阱] = R: ", config.color10);
        parseConfig(line, "# 视野[暴露] = R: ", config.color11);
        parseConfig(line, "# 自瞄[落点] = R: ", config.color12);
        parseConfig(line, "# 一技能颜色 = R: ", config.Skill1Color);
        parseConfig(line, "# 二技能颜色 = R: ", config.Skill2Color);
        parseConfig(line, "# 三技能颜色 = R: ", config.Skill3Color);
        
        parseConfig(line, "# 手指[控制] == ", Volume);
        
        parseConfig(line, "# 输入[卡密] == ", kami);
        parseConfig(line, "# 野怪[血量颜色] = R: ", config.WildBloodColor);

        // 新增野怪文本大小配置解析
        parseConfig(line, "# 野怪血量文本[大小] == ", config.WildBloodTextSize);
        parseConfig(line, "# 野怪时间文本[大小] == ", config.WildTimerTextSize);
        parseConfig(line, "# 野怪实体血量[大小] == ", config.WildEntityBloodSize);
        parseConfig(line, "# 录屏[开关] == ", permeate_record);

        parseConfig(line, "# 自瞄[视野] == ", Aim.vision);
        parseConfig(line, "# 自瞄[范围] == ", Aim.scope);
        parseConfig(line, "# 自瞄[显示目标] == ", Aim.Showtarget);
        parseConfig(line, "# 触发[开关] == ", Aim.trigger);
        parseConfig(line, "# 左侧[开关] == ", Aim.Leftport);
        parseConfig(line, "# 自瞄[角度] == ", Aim.angle);
        parseConfig(line, "# 自瞄[距离] == ", Aim.distance);
        parseConfig(line, "# 预测[强度] == ", Aim.Predictionsed);
        parseConfig(line, "# 平滑[强度] == ", Aim.Smoothness);
        parseConfig(line, "# 子弹[速度] == ", Aim.Bulletspeed);
        parseConfig(line, "# 移速[干预] == ", Aim.移速干预);
        parseConfig(line, "# 自动[识别] == ", Aim.aimAutoDetect);
        parseConfig(line, "# 触发[位置X] == ", Aim.TriggerpositionX);
        parseConfig(line, "# 触发[位置Y] == ", Aim.TriggerpositionY);
        parseConfig(line, "# 触发[大小] == ", Aim.TriggerSize);
    }
    configFile.close();
}

void saveConfig() {
    runtime_paths::EnsureRuntimeDirectories();
    ofstream configFile(runtime_paths::MainConfigFile());
    if (configFile.is_open()) {

        configFile << "int //卡密配置//\n";
        configFile << "# 输入[卡密] == " << kami << "\n";


        configFile << "int //功能配置//\n";
        
        configFile << "# 血量[头像] == " << (config.Pattern ? "开" : "关") << "\n";
        configFile << "# 射线[实体] == " << (config.Ray ? "开" : "关") << "\n";
        configFile << "# 方框[实体] == " << (config.Box ? "开" : "关") << "\n";
        configFile << "# 实体[头像] == " << (config.Entity ? "开" : "关") << "\n";
        configFile << "# 回城[绘制] == " << (config.Home ? "开" : "关") << "\n";
        configFile << "# 技能[实体] == " << (config.Skill ? "开" : "关") << "\n";
        configFile << "# 技能[次数] == " << (config.SkillTimes ? "开" : "关") << "\n";
        configFile << "# 技能[视野] == " << (config.Physicalskills ? "开" : "关") << "\n";        
        configFile << "# 实体技能[样式] == " << config.SkillStyle << "\n";
        configFile << "# 面板[绘制] == " << (config.Panel ? "开" : "关") << "\n";
        configFile << "# 兵线[绘制] == " << (config.Bing ? "开" : "关") << "\n";
        configFile << "# 野怪[绘制] == " << (config.Creeps ? "开" : "关") << "\n";
        configFile << "# 录屏[开关] == " << (permeate_record ? "开" : "关") << "\n";
        configFile << "# 模拟[触摸] == " << (LoadTouch ? "开" : "关") << "\n";
        configFile << "# 自动[斩杀] == " << (config.behead ? "开" : "关") << "\n";
        configFile << "# 斩杀[位置] == " << (config.behPos ? "开" : "关") << "\n";
        configFile << "# 斩杀[范围] == " << (config.Displayrange ? "开" : "关") << "\n";
        configFile << "# 自动[惩戒] == " << (config.Wildiscipline ? "开" : "关") << "\n";
        configFile << "# 惩戒[位置] == " << (config.Wildisciplinepos ? "开" : "关") << "\n";
        configFile << "# 惩戒[范围] == " << (config.Wildisciplineange ? "开" : "关") << "\n";
        configFile << "# 露视野[惩戒] == " << (config.WildisciplinePeople ? "开" : "关") << "\n";
        configFile << "# 自动[净化] == " << (config.purification ? "开" : "关") << "\n";
        configFile << "# 净化[位置] == " << (config.purificationpos ? "开" : "关") << "\n";
        configFile << "# 净化[范围] == " << (config.purificationange ? "开" : "关") << "\n";
        configFile << "# 显示一技能 == " << (config.ShowSkill1 ? "开" : "关") << "\n";
        configFile << "# 显示二技能 == " << (config.ShowSkill2 ? "开" : "关") << "\n";
        configFile << "# 显示三技能 == " << (config.ShowSkill3 ? "开" : "关") << "\n";
        configFile << "# 自动[飞雷神] == " << (config.fly ? "开" : "关") << "\n";
        configFile << "# 飞雷神[位置] == " << (config.Flypos ? "开" : "关") << "\n";
        configFile << "# 自动[卡CD] == " << (config.cardCD ? "开" : "关") << "\n";
        configFile << "# 卡CD[位置] == " << (config.cardCDpos ? "开" : "关") << "\n";
        configFile << "# 野怪[血量]地图 == " << (config.CreepsMap ? "开" : "关") << "\n";
        configFile << "# 后羿大鸟[绘制] == " << (config.DrawBird ? "开" : "关") << "\n";
        configFile << "# 视野暴露[开关] == " << (config.Visionexposure ? "开" : "关") << "\n";
        configFile << "# 手指[控制] == " << (Volume ? "开" : "关") << "\n";
        configFile << "# 版本[控制] == " << config.版本控制 << "\n";
        configFile << "# 控制[类型] == " << ControlType << "\n";
        configFile << "# 模块[获取方式] == " << config.模块获取方式 << "\n";
        configFile << "# 多线程[自瞄] == " << (config.多线程自瞄 ? "开" : "关") << "\n";
        configFile << "# UI[主题] == " << config.ui_theme << "\n";
        configFile << "# 上传[模式] == " << config.upload_mode << "\n";
        configFile << "# 触控[采样率] == " << config.touch_sample_rate << "\n";
        configFile << "# 触控[限制开关] == " << (config.touch_rate_limit_enable ? "开" : "关") << "\n";
        configFile << "# 触控[自适应] == " << (config.touch_adaptive_mode ? "开" : "关") << "\n";
        configFile << "# 触控[自适应阈值] == " << config.touch_adaptive_threshold << "\n";
        configFile << "# 触控[插值开关] == " << (config.touch_interpolation_enable ? "开" : "关") << "\n";
        configFile << "# 触控[缓冲区大小] == " << config.touch_buffer_size << "\n";
        configFile << "# 自定义[颜色开关] == " << (config.use_custom_colors ? "开" : "关") << "\n";
        
        // 自定义颜色配置保存
        configFile << "# 窗口[背景色] == " << config.window_bg_color[0] << "," << config.window_bg_color[1] << "," << config.window_bg_color[2] << "," << config.window_bg_color[3] << "\n";
        configFile << "# 子窗口[背景色] == " << config.child_bg_color[0] << "," << config.child_bg_color[1] << "," << config.child_bg_color[2] << "," << config.child_bg_color[3] << "\n";
        configFile << "# 弹窗[背景色] == " << config.popup_bg_color[0] << "," << config.popup_bg_color[1] << "," << config.popup_bg_color[2] << "," << config.popup_bg_color[3] << "\n";
        configFile << "# 边框[颜色] == " << config.border_color[0] << "," << config.border_color[1] << "," << config.border_color[2] << "," << config.border_color[3] << "\n";
        configFile << "# 标题[背景色] == " << config.title_bg_color[0] << "," << config.title_bg_color[1] << "," << config.title_bg_color[2] << "," << config.title_bg_color[3] << "\n";
        configFile << "# 标题[活动背景色] == " << config.title_bg_active_color[0] << "," << config.title_bg_active_color[1] << "," << config.title_bg_active_color[2] << "," << config.title_bg_active_color[3] << "\n";
        configFile << "# 标题[折叠背景色] == " << config.title_bg_collapsed_color[0] << "," << config.title_bg_collapsed_color[1] << "," << config.title_bg_collapsed_color[2] << "," << config.title_bg_collapsed_color[3] << "\n";
        configFile << "# 按钮[颜色] == " << config.button_color[0] << "," << config.button_color[1] << "," << config.button_color[2] << "," << config.button_color[3] << "\n";
        configFile << "# 按钮[悬停颜色] == " << config.button_hovered_color[0] << "," << config.button_hovered_color[1] << "," << config.button_hovered_color[2] << "," << config.button_hovered_color[3] << "\n";
        configFile << "# 按钮[按下颜色] == " << config.button_active_color[0] << "," << config.button_active_color[1] << "," << config.button_active_color[2] << "," << config.button_active_color[3] << "\n";
        configFile << "# 文本[颜色] == " << config.text_color[0] << "," << config.text_color[1] << "," << config.text_color[2] << "," << config.text_color[3] << "\n";
        configFile << "# 文本[禁用颜色] == " << config.text_disabled_color[0] << "," << config.text_disabled_color[1] << "," << config.text_disabled_color[2] << "," << config.text_disabled_color[3] << "\n";
        configFile << "# 框架[背景色] == " << config.frame_bg_color[0] << "," << config.frame_bg_color[1] << "," << config.frame_bg_color[2] << "," << config.frame_bg_color[3] << "\n";
        configFile << "# 框架[悬停背景色] == " << config.frame_bg_hovered_color[0] << "," << config.frame_bg_hovered_color[1] << "," << config.frame_bg_hovered_color[2] << "," << config.frame_bg_hovered_color[3] << "\n";
        configFile << "# 框架[活动背景色] == " << config.frame_bg_active_color[0] << "," << config.frame_bg_active_color[1] << "," << config.frame_bg_active_color[2] << "," << config.frame_bg_active_color[3] << "\n";
        configFile << "# 标签页[颜色] == " << config.tab_color[0] << "," << config.tab_color[1] << "," << config.tab_color[2] << "," << config.tab_color[3] << "\n";
        configFile << "# 标签页[悬停颜色] == " << config.tab_hovered_color[0] << "," << config.tab_hovered_color[1] << "," << config.tab_hovered_color[2] << "," << config.tab_hovered_color[3] << "\n";
        configFile << "# 标签页[活动颜色] == " << config.tab_active_color[0] << "," << config.tab_active_color[1] << "," << config.tab_active_color[2] << "," << config.tab_active_color[3] << "\n";
        configFile << "# 标签页[未聚焦颜色] == " << config.tab_unfocused_color[0] << "," << config.tab_unfocused_color[1] << "," << config.tab_unfocused_color[2] << "," << config.tab_unfocused_color[3] << "\n";
        configFile << "# 标签页[未聚焦活动颜色] == " << config.tab_unfocused_active_color[0] << "," << config.tab_unfocused_active_color[1] << "," << config.tab_unfocused_active_color[2] << "," << config.tab_unfocused_active_color[3] << "\n";
        configFile << "# 滚动条[背景色] == " << config.scrollbar_bg_color[0] << "," << config.scrollbar_bg_color[1] << "," << config.scrollbar_bg_color[2] << "," << config.scrollbar_bg_color[3] << "\n";
        configFile << "# 滚动条[把手颜色] == " << config.scrollbar_grab_color[0] << "," << config.scrollbar_grab_color[1] << "," << config.scrollbar_grab_color[2] << "," << config.scrollbar_grab_color[3] << "\n";
        configFile << "# 滚动条[把手悬停颜色] == " << config.scrollbar_grab_hovered_color[0] << "," << config.scrollbar_grab_hovered_color[1] << "," << config.scrollbar_grab_hovered_color[2] << "," << config.scrollbar_grab_hovered_color[3] << "\n";
        configFile << "# 滚动条[把手活动颜色] == " << config.scrollbar_grab_active_color[0] << "," << config.scrollbar_grab_active_color[1] << "," << config.scrollbar_grab_active_color[2] << "," << config.scrollbar_grab_active_color[3] << "\n";
        configFile << "# 勾选[标记颜色] == " << config.check_mark_color[0] << "," << config.check_mark_color[1] << "," << config.check_mark_color[2] << "," << config.check_mark_color[3] << "\n";
        configFile << "# 滑块[把手颜色] == " << config.slider_grab_color[0] << "," << config.slider_grab_color[1] << "," << config.slider_grab_color[2] << "," << config.slider_grab_color[3] << "\n";
        configFile << "# 滑块[把手活动颜色] == " << config.slider_grab_active_color[0] << "," << config.slider_grab_active_color[1] << "," << config.slider_grab_active_color[2] << "," << config.slider_grab_active_color[3] << "\n";
        configFile << "# 头部[颜色] == " << config.header_color[0] << "," << config.header_color[1] << "," << config.header_color[2] << "," << config.header_color[3] << "\n";
        configFile << "# 头部[悬停颜色] == " << config.header_hovered_color[0] << "," << config.header_hovered_color[1] << "," << config.header_hovered_color[2] << "," << config.header_hovered_color[3] << "\n";
        configFile << "# 头部[活动颜色] == " << config.header_active_color[0] << "," << config.header_active_color[1] << "," << config.header_active_color[2] << "," << config.header_active_color[3] << "\n";
        configFile << "# 分隔符[颜色] == " << config.separator_color[0] << "," << config.separator_color[1] << "," << config.separator_color[2] << "," << config.separator_color[3] << "\n";
        configFile << "# 分隔符[悬停颜色] == " << config.separator_hovered_color[0] << "," << config.separator_hovered_color[1] << "," << config.separator_hovered_color[2] << "," << config.separator_hovered_color[3] << "\n";
        configFile << "# 分隔符[活动颜色] == " << config.separator_active_color[0] << "," << config.separator_active_color[1] << "," << config.separator_active_color[2] << "," << config.separator_active_color[3] << "\n";
        
        configFile << "\nint //参数配置//\n";
        configFile << "# 头像[大小] == " << config.Txsize << "\n";
        configFile << "# 地图[左右] == " << config.Txabout << "\n";
        configFile << "# 地图[上下] == " << config.Txupdown << "\n";
        configFile << "# 地图[方框] == " << (config.MinimapBox ? "开" : "关") << "\n";
        configFile << "# 地图[限制] == " << (config.MinimapClamp ? "开" : "关") << "\n";
        configFile << "# 地图[左边界] == " << (config.MinimapClampLeft ? "开" : "关") << "\n";
        configFile << "# 地图[上边界] == " << (config.MinimapClampTop ? "开" : "关") << "\n";
        configFile << "# 地图[右边界] == " << (config.MinimapClampRight ? "开" : "关") << "\n";
        configFile << "# 地图[下边界] == " << (config.MinimapClampBottom ? "开" : "关") << "\n";
        configFile << "# 方框[左边微调] == " << config.MinimapBoxLeft << "\n";
        configFile << "# 方框[上边微调] == " << config.MinimapBoxTop << "\n";
        configFile << "# 方框[右边微调] == " << config.MinimapBoxRight << "\n";
        configFile << "# 方框[下边微调] == " << config.MinimapBoxBottom << "\n";
        configFile << "# 面板[左右] == " << config.Mbabout << "\n";
        configFile << "# 面板[上下] == " << config.Mbupdown << "\n";
        configFile << "# 实体[左右] == " << config.EntityX << "\n";
        configFile << "# 实体[上下] == " << config.EntityY << "\n";
        configFile << "# 相机[高度] == " << config.God << "\n";
        configFile << "# 射线[距离] == " << config.RayDistance << "\n";
        configFile << "# 射线[粗细] == " << config.Raythickness << "\n";
        configFile << "# 暴露[上下] == " << config.exposedY << "\n";
       
        configFile << "# 地图[缩放] == " << config.mapinterval << "\n";
        configFile << "# 野怪[缩放] == " << config.WildScale << "\n";
        configFile << "# 兵线[缩放] == " << config.TroopScale << "\n";
        configFile << "# 血量[样式] == " << config.BloodBarStyle << "\n";
        configFile << "# 方框[判断] == " << config.Boxjudgment << "\n";
        configFile << "# 面板[样式] == " << config.Panelstyle << "\n";
        configFile << "# 暴露[样式] == " << config.exposedstyle << "\n";
        configFile << "# 兵线[实体] == " << config.TroopEntity << "\n";
        configFile << "# 野怪[实体] == " << config.Wildentity << "\n";
        configFile << "# 野怪[圆点] == " << config.WildMinimapDot << "\n";
        configFile << "# 实体[判断] == " << config.Entityjudgment << "\n";
        configFile << "# 小地图[判断] == " << config.MinimapEntityjudgment << "\n";
        
        configFile << "# 刷新[帧率] == " << FPS << "\n";
        
        // 野怪文本大小配置
        configFile << "# 野怪血量文本[大小] == " << config.WildBloodTextSize << "\n";
        configFile << "# 野怪时间文本[大小] == " << config.WildTimerTextSize << "\n";
        configFile << "# 野怪实体血量[大小] == " << config.WildEntityBloodSize << "\n";
        configFile << "# 卡CD[位置] == " << (config.cardCDpos ? "开" : "关") << "\n";
        
        configFile << "\nint //触摸配置//\n";
        configFile << "# 斩杀距离 == " << config.Killdistance << "\n";
        configFile << "# 斩杀血量比例 == " << config.KillBloodRatio << "\n";
        configFile << "# 惩戒距离 == " << config.Punishment << "\n";        
        configFile << "# 惩戒速度倍率 == " << config.PunishmentSpeed << "\n";        
        configFile << "# 净化距离 == " << config.purdistance << "\n";        
        configFile << "# 斩杀位置X == " << Touchobj.beheadX << "\n";
        configFile << "# 斩杀位置Y == " << Touchobj.beheadY << "\n";
        configFile << "# 惩戒位置X == " << Touchobj.PunishmentX << "\n";
        configFile << "# 惩戒位置Y == " << Touchobj.PunishmentY << "\n";
        configFile << "# 净化位置X == " << Touchobj.purificationX << "\n";
        configFile << "# 净化位置Y == " << Touchobj.purificationY << "\n";

        // 瑶自动脱盾功能配置
        configFile << "# 瑶自动脱盾 == " << (config.yaoShieldBreak ? "开" : "关") << "\n";
        configFile << "# 瑶脱盾位置 == " << (config.yaoShieldBreakPos ? "开" : "关") << "\n";
        configFile << "# 瑶脱盾位置X == " << config.yaoShieldBreakX << "\n";
        configFile << "# 瑶脱盾位置Y == " << config.yaoShieldBreakY << "\n";
        configFile << "# 瑶脱盾阈值 == " << config.yaoShieldBreakThreshold << "\n";        
        configFile << "# 飞雷神延迟 == " << config.FlyDelay << "\n";       
        configFile << "# 飞雷神位置X == " << Touchobj.flyX << "\n";
        configFile << "# 飞雷神位置Y == " << Touchobj.flyY << "\n";
        configFile << "# 飞雷神[坐标X] == " << Fly.X << "\n";       
        configFile << "# 飞雷神[坐标Y] == " << Fly.Y << "\n";     
        configFile << "# 飞雷神[触发区域大小] == " << Fly.size << "\n";     
        configFile << "# 飞雷神[二技能X] == " << Touchobj.Space2X << "\n";
        configFile << "# 飞雷神[二技能Y] == " << Touchobj.Space2Y << "\n";
        configFile << "# 典韦一技能解控位置X == " << Touchobj.典韦解控一技能X << "\n";
        configFile << "# 典韦一技能解控位置Y == " << Touchobj.典韦解控一技能Y << "\n";
        configFile << "# 典韦三技能解控位置X == " << Touchobj.典韦解控三技能X << "\n";
        configFile << "# 典韦三技能解控位置Y == " << Touchobj.典韦解控三技能Y << "\n";
        configFile << "# 卡CD位置X == " << Touchobj.cardCDX << "\n";
        configFile << "# 卡CD位置Y == " << Touchobj.cardCDY << "\n";
        configFile << "# 卡CD触发区域X == " << CardCD.X << "\n";
        configFile << "# 卡CD触发区域Y == " << CardCD.Y << "\n";
        configFile << "# 卡CD触发区域大小 == " << CardCD.size << "\n";
        configFile << "# 卡CD触发延迟 == " << config.cardCDTrigDelay << "\n";
        configFile << "# 卡CD重复次数 == " << config.cardCDRepeatCount << "\n";
        
        configFile << "\nint //自瞄配置//\n";
        //configFile << "# 自瞄[开关] == " << (Aim.Start ? "开" : "关") << "\n";
        configFile << "# 自瞄[范围] == " << (Aim.scope ? "开" : "关") << "\n";
        configFile << "# 自瞄[距离] == " << Aim.distance << "\n";
        configFile << "# 视野[判断] == " << (Aim.vision ? "开" : "关") << "\n";
        configFile << "# 自瞄[角度] == " << Aim.angle << "\n";
        configFile << "# 自瞄[类型] == " << Aim.mode << "\n";
        configFile << "# 自瞄[平滑] == " << Aim.Smoothness << "\n";
        configFile << "# 自瞄[优化] == " << Aim.Enable << "\n";
        configFile << "# 子弹[速度] == " << Aim.Bulletspeed << "\n";
        configFile << "# 目标[类型] == " << Aim.select_mode << "\n";
        //configFile << "# 显示[目标] == " << (Aim.Showtarget ? "开" : "关") << "\n";
        configFile << "# 双指[触发] == " << (Aim.trigger ? "开" : "关") << "\n";
        configFile << "# 充电[方向] == " << (Aim.Leftport ? "开" : "关") << "\n";
        configFile << "# 预判[幅度] == " << Aim.Predictionsed << "\n";
        configFile << "# 移速[干预] == " << (Aim.移速干预 ? "开" : "关") << "\n";
        configFile << "# 精确索敌[一技能] == " << (Aim.enableSkill1 ? "开" : "关") << "\n";
        configFile << "# 精确索敌[二技能] == " << (Aim.enableSkill2 ? "开" : "关") << "\n";
        configFile << "# 精确索敌[三技能] == " << (Aim.enableSkill3 ? "开" : "关") << "\n";
        configFile << "# 自动[识别] == " << (Aim.aimAutoDetect ? "开" : "关") << "\n";
        configFile << "# 触发[位置X] == " << Aim.TriggerpositionX << "\n";
        configFile << "# 触发[位置Y] == " << Aim.TriggerpositionY << "\n";
        configFile << "# 触发[大小] == " << Aim.TriggerSize << "\n";
        
        configFile << "\nint //颜色配置//\n";
        configFile << fixed << setprecision(6); // 设置格式
        configFile << "# 一技能颜色 = R: " << config.Skill1Color.x << " G: " << config.Skill1Color.y << " B: " << config.Skill1Color.z << " A: " << config.Skill1Color.w << "\n";
        configFile << "# 二技能颜色 = R: " << config.Skill2Color.x << " G: " << config.Skill2Color.y << " B: " << config.Skill2Color.z << " A: " << config.Skill2Color.w << "\n"; 
        configFile << "# 三技能颜色 = R: " << config.Skill3Color.x << " G: " << config.Skill3Color.y << " B: " << config.Skill3Color.z << " A: " << config.Skill3Color.w << "\n";
        configFile << "# 血量[暴露] = R: " << config.color1.x << " G: " << config.color1.y << " B: " << config.color1.z << " A: " << config.color1.w << "\n";
        configFile << "# 血量[安全] = R: " << config.color2.x << " G: " << config.color2.y << " B: " << config.color2.z << " A: " << config.color2.w << "\n";
        configFile << "# 射线[射线] = R: " << config.color3.x << " G: " << config.color3.y << " B: " << config.color3.z << " A: " << config.color3.w << "\n";
        configFile << "# 方框[方框] = R: " << config.color4.x << " G: " << config.color4.y << " B: " << config.color4.z << " A: " << config.color4.w << "\n";
        configFile << "# 实体[大招] = R: " << config.color5.x << " G: " << config.color5.y << " B: " << config.color5.z << " A: " << config.color5.w << "\n";
        configFile << "# 实体[技能] = R: " << config.color6.x << " G: " << config.color6.y << " B: " << config.color6.z << " A: " << config.color6.w << "\n";
        configFile << "# 兵线[圆点] = R: " << config.color7.x << " G: " << config.color7.y << " B: " << config.color7.z << " A: " << config.color7.w << "\n";
        configFile << "# 野怪[圆点] = R: " << config.color8.x << " G: " << config.color8.y << " B: " << config.color8.z << " A: " << config.color8.w << "\n";
        configFile << "# 野怪[血量颜色] = R: " << config.WildBloodColor.x << " G: " << config.WildBloodColor.y << " B: " << config.WildBloodColor.z << " A: " << config.WildBloodColor.w << "\n";
        configFile << "# 野怪[血量] = R: " << config.color9.x << " G: " << config.color9.y << " B: " << config.color9.z << " A: " << config.color9.w << "\n";
        configFile << "# 野怪[陷阱] = R: " << config.color10.x << " G: " << config.color10.y << " B: " << config.color10.z << " A: " << config.color10.w << "\n";
        configFile << "# 视野[暴露] = R: " << config.color11.x << " G: " << config.color11.y << " B: " << config.color11.z << " A: " << config.color11.w << "\n";
        configFile << "# 自瞄[落点] = R: " << config.color12.x << " G: " << config.color12.y << " B: " << config.color12.z << " A: " << config.color12.w << "\n";
        configFile << "# 野怪[实体血量] = R: " << config.color13.x << " G: " << config.color13.y << " B: " << config.color13.z << " A: " << config.color13.w << "\n";
        configFile << "\nint //使用驱动//\n";
        configFile << "# 驱动[类型] == " << Drivermodel << "\n";
        configFile << "/* \n等于0 -- RT驱动\n 等于1 -- RT新节点驱动\n 等于2 -- RTHOOK驱动 \n 等于3 -- DitPro驱动\n 等于4 -- 纯C读写\n 等于5 -- KPM驱动\n 等于6 -- 橘子6.0驱动\n 等于7 -- TwT驱动\n 等于8 -- Paradise驱动\n*/" << "\n";
        
        configFile << "\nint //模块获取//\n";
        configFile << "# 模块[获取方式] == " << config.模块获取方式 << "\n";
        configFile << "/* \n等于0 -- 驱动获取模块（推荐）\n 等于1 -- 外部获取模块\n*/" << "\n";

        configFile.close();
    }
} 

// 新增：为指定英雄保存自瞄配置
void saveAimConfigForHero(int heroId) {
    runtime_paths::EnsureRuntimeDirectories();
    std::string filename = runtime_paths::HeroAimFile(heroId);
    std::ofstream configFile(filename);
    if (configFile.is_open()) {
        configFile << "int //英雄" << heroId << "自瞄配置//\n";
        configFile << "# 自瞄[范围] == " << (Aim.scope ? "开" : "关") << "\n";
        configFile << "# 自瞄[距离] == " << Aim.distance << "\n";
        configFile << "# 视野[判断] == " << (Aim.vision ? "开" : "关") << "\n";
        configFile << "# 自瞄[角度] == " << Aim.angle << "\n";
        configFile << "# 自瞄[类型] == " << Aim.mode << "\n";
        configFile << "# 自瞄[平滑] == " << Aim.Smoothness << "\n";
        configFile << "# 自瞄[优化] == " << Aim.Enable << "\n";
        configFile << "# 子弹[速度] == " << Aim.Bulletspeed << "\n";
        configFile << "# 目标[类型] == " << Aim.select_mode << "\n";
        configFile << "# 双指[触发] == " << (Aim.trigger ? "开" : "关") << "\n";
        configFile << "# 充电[方向] == " << (Aim.Leftport ? "开" : "关") << "\n";
        configFile << "# 预判[幅度] == " << Aim.Predictionsed << "\n";
        configFile << "# 移速[干预] == " << (Aim.移速干预 ? "开" : "关") << "\n";
        configFile << "# 精确索敌[一技能] == " << (Aim.enableSkill1 ? "开" : "关") << "\n";
        configFile << "# 精确索敌[二技能] == " << (Aim.enableSkill2 ? "开" : "关") << "\n";
        configFile << "# 精确索敌[三技能] == " << (Aim.enableSkill3 ? "开" : "关") << "\n";
        configFile << "# 自动[识别] == " << (Aim.aimAutoDetect ? "开" : "关") << "\n";
        configFile << "# 触发[位置X] == " << Aim.TriggerpositionX << "\n";
        configFile << "# 触发[位置Y] == " << Aim.TriggerpositionY << "\n";
        configFile << "# 触发[大小] == " << Aim.TriggerSize << "\n";

        // 防摆头配置
        configFile << "# 防摆头[启用] == " << (config.防摆头 ? "开" : "关") << "\n";
        configFile << "# 摆头预判缩减比例 == " << config.摆头预判缩减比例 << "\n";
        configFile << "# 渐变预判[启用] == " << (config.渐变预判 ? "开" : "关") << "\n";
        configFile << "# 渐变预判[速度] == " << config.渐变预判速度 << "\n";
        configFile << "# 朝向变化阈值 == " << config.朝向变化阈值 << "\n";
        
        configFile.close();
    }
}

// 内置英雄配置结构体
struct BuiltinHeroAimConfig {
    float distance;
    bool vision;
    float angle;
    int mode;
    float Smoothness;
    int Enable;
    float Bulletspeed;
    int select_mode;
    bool trigger;
    bool Leftport;
    float Predictionsed;
    bool 移速干预;
    bool enableSkill1;
    bool enableSkill2;
    bool enableSkill3;
    bool 防摆头;
    float 摆头预判缩减比例;
    bool 渐变预判;
    float 渐变预判速度;
    float 朝向变化阈值;
};

// 内置英雄配置表
static const std::unordered_map<int, BuiltinHeroAimConfig> BuiltinHeroConfigs = {
    // 英雄175配置
    {175, {
        13823.5f,  // distance
        false,  // vision
        360.0f,  // angle
        1,  // mode
        0.4f,  // Smoothness
        0,  // Enable
        10294.1f,  // Bulletspeed
        4,  // select_mode
        false,  // trigger
        false,  // Leftport
        7.7f,  // Predictionsed
        true,  // 移速干预
        true,  // enableSkill1
        true,  // enableSkill2
        true,  // enableSkill3
        true,  // 防摆头
        10.0f,  // 摆头预判缩减比例
        true,  // 渐变预判
        0.146f,  // 渐变预判速度
        90.0f  // 朝向变化阈值
    }},
    // 英雄195配置
    {195, {
        8696.0f,  // distance
        false,  // vision
        360.0f,  // angle
        1,  // mode
        0.7f,  // Smoothness
        1,  // Enable
        31470.6f,  // Bulletspeed
        4,  // select_mode
        false,  // trigger
        false,  // Leftport
        7.8f,  // Predictionsed
        true,  // 移速干预
        true,  // enableSkill1
        true,  // enableSkill2
        true,  // enableSkill3
        true,  // 防摆头
        87.6f,  // 摆头预判缩减比例
        true,  // 渐变预判
        0.021f,  // 渐变预判速度
        60.0f  // 朝向变化阈值
    }},
    // 英雄196配置 (百里守约)
    {196, {
        25000.0f,  // distance
        false,  // vision
        360.0f, // angle
        1,      // mode
        0.2f,   // Smoothness
        0,      // Enable
        12500.0f, // Bulletspeed
        4,      // select_mode
        false,  // trigger
        false,  // Leftport
        8.2f,   // Predictionsed
        true,   // 移速干预
        false,  // enableSkill1
        true,   // enableSkill2
        false,  // enableSkill3
        true,   // 防摆头
        100.0f, // 摆头预判缩减比例
        true,   // 渐变预判
        0.106f, // 渐变预判速度
        10.0f   // 朝向变化阈值
    }}
};

// 应用内置配置的辅助函数
void applyBuiltinConfig(const BuiltinHeroAimConfig& builtinConfig) {
    Aim.distance = builtinConfig.distance;
    Aim.vision = builtinConfig.vision;
    Aim.angle = builtinConfig.angle;
    Aim.mode = builtinConfig.mode;
    Aim.Smoothness = builtinConfig.Smoothness;
    Aim.Enable = builtinConfig.Enable;
    Aim.Bulletspeed = builtinConfig.Bulletspeed;
    Aim.select_mode = builtinConfig.select_mode;
    Aim.trigger = builtinConfig.trigger;
    Aim.Leftport = builtinConfig.Leftport;
    Aim.Predictionsed = builtinConfig.Predictionsed;
    Aim.移速干预 = builtinConfig.移速干预;
    Aim.enableSkill1 = builtinConfig.enableSkill1;
    Aim.enableSkill2 = builtinConfig.enableSkill2;
    Aim.enableSkill3 = builtinConfig.enableSkill3;
    config.防摆头 = builtinConfig.防摆头;
    config.摆头预判缩减比例 = builtinConfig.摆头预判缩减比例;
    config.渐变预判 = builtinConfig.渐变预判;
    config.渐变预判速度 = builtinConfig.渐变预判速度;
    config.朝向变化阈值 = builtinConfig.朝向变化阈值;
}

// 新增：为指定英雄加载自瞄配置
void loadAimConfigForHero(int heroId) {
    runtime_paths::EnsureRuntimeDirectories();
    std::string filename = runtime_paths::HeroAimFile(heroId);
    std::ifstream configFile(filename);
    
    bool configLoaded = false;
    
    if (configFile.is_open()) {
        // 尝试从文件加载配置
        std::string line;
        while (std::getline(configFile, line)) {
            parseConfig(line, "# 自瞄[范围] == ", Aim.scope);
            parseConfig(line, "# 自瞄[距离] == ", Aim.distance);
            parseConfig(line, "# 视野[判断] == ", Aim.vision);
            parseConfig(line, "# 自瞄[角度] == ", Aim.angle);
            parseConfig(line, "# 自瞄[类型] == ", Aim.mode);
            parseConfig(line, "# 自瞄[平滑] == ", Aim.Smoothness);
            parseConfig(line, "# 自瞄[优化] == ", Aim.Enable);
            parseConfig(line, "# 子弹[速度] == ", Aim.Bulletspeed);
            parseConfig(line, "# 目标[类型] == ", Aim.select_mode);
            parseConfig(line, "# 双指[触发] == ", Aim.trigger);
            parseConfig(line, "# 充电[方向] == ", Aim.Leftport);
            parseConfig(line, "# 预判[幅度] == ", Aim.Predictionsed);
            parseConfig(line, "# 移速[干预] == ", Aim.移速干预);
            parseConfig(line, "# 精确索敌[一技能] == ", Aim.enableSkill1);
            parseConfig(line, "# 精确索敌[二技能] == ", Aim.enableSkill2);
            parseConfig(line, "# 精确索敌[三技能] == ", Aim.enableSkill3);
            parseConfig(line, "# 自动[识别] == ", Aim.aimAutoDetect);
            parseConfig(line, "# 触发[位置X] == ", Aim.TriggerpositionX);
            parseConfig(line, "# 触发[位置Y] == ", Aim.TriggerpositionY);
            parseConfig(line, "# 触发[大小] == ", Aim.TriggerSize);

            // 防摆头配置解析
            parseConfig(line, "# 防摆头[启用] == ", config.防摆头);
            parseConfig(line, "# 摆头预判缩减比例 == ", config.摆头预判缩减比例);
            parseConfig(line, "# 渐变预判[启用] == ", config.渐变预判);
            parseConfig(line, "# 渐变预判[速度] == ", config.渐变预判速度);
            parseConfig(line, "# 朝向变化阈值 == ", config.朝向变化阈值);
        }
        configFile.close();
        configLoaded = true;
    }
    
    // 如果文件配置不存在，尝试使用内置配置
    if (!configLoaded) {
        auto it = BuiltinHeroConfigs.find(heroId);
        if (it != BuiltinHeroConfigs.end()) {
            applyBuiltinConfig(it->second);
            printf("[内置配置] 英雄%d使用内置配置\n", heroId);
        }
    }
} 
