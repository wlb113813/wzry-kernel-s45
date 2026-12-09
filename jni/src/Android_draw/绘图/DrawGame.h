#include "Memory.h"
#include "Variables.h"
#include "DrawTool.h"
#include "Touch.h"
#include "../../include/Android_draw/draw.h"
#include <arpa/inet.h>
#include <cmath>
#include <algorithm>
#include <string>
#include <cstdlib>
#include <ctime>
#include <chrono>
#include <atomic>
#include <vector>
#include <set>
#include <unordered_map>
#include <mutex>
#include <cerrno>
#include "IsCharacter.h"
#include "Injection.h"
#include "s43_coord_export.h"
#include "log1.h"

// 链路诊断节流: 每 60 帧打一次, 进程接入后第一帧也强制打。
// adb logcat -s Moon-Mem  来看
static uint64_t g_chain_frame = 0;
#define CHAIN_LOG_EVERY 60
#define CHAIN_LOG_TICK() (++g_chain_frame)
#define CHAIN_LOG_NOW() (g_chain_frame <= 3 || (g_chain_frame % CHAIN_LOG_EVERY) == 0)
#define BYTE16 0x00000010
using EnemyCoordCacheValue = struct Coord;
static EnemyCoordCacheValue lastValidEnemyCoord[BYTE16]{};
static uintptr_t lastValidEnemyAddress[BYTE16]{};
static std::chrono::steady_clock::time_point lastValidEnemyCoordAt[BYTE16]{};
#define ENABLE_AUTO_SMITE_LOG 0

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

extern bool shouldShowAimStatus();
void DrawAimDebugInfo();

void DrawAvatarSelectionCircle(ImDrawList *Draw);
void HandleAvatarTouchSelection();

void DrawRadialSelectionWheel(ImDrawList *Draw);
void HandleRadialTouchSelection();

static int currentZMXPath = -1;

string Summoner;
string imeihome;
static char g_Version[512] = {0};

// S44 本地数据(取自 QY 项目本地 JSON, preview.ver=1104010103):
// Start(game_state) = 0x2F54  → 直接写进 readI32(Core_bss + 0x2F54)
// Game             = 0x2538  → 直接写进 readPtr(Core_bss + 0x2538)
// MatrixValue      = 0x56B548 → 直接写进 readPtr(Cppp_bss + 0x56B548)
int 数据 = 0;
int StartGame;
int Gamenotstart = -1;

extern bool 悬浮窗;

static bool resetMapping = false;

static bool 已加载英雄资源 = false;

int x[BYTE16];
int y[BYTE16];
int id[BYTE16];
int FxwNumberN;
bool FxwNumberN_bool;
uint64_t Cppp = 0;
uint64_t Cppp_bss = 0;
uint64_t Core = 0;
uint64_t Core_bss = 0;

float Matrix[16];
float acuteAngle[BYTE16];

bool initialization = false;
static std::atomic<bool> godAutoEnabledForCurrentProcess{false};

extern Vector2 FirstPos;
extern Vector2 CurrentPos;
extern Vector2 downPos;
extern Vector2 upLoadPos;
extern Vector2 upLoadPosN;
extern Vector2 Angle;
extern Vector2 Predictions[BYTE16];

int disci;

int small_hp;
int small_dist;

int mindex;
float minAngle;
float Rightangle = 90;
long AimTarget;
long localplayerCamp;
bool isAimDown = false;
std::atomic_bool skillPressAny{false};
std::atomic_uint64_t aimAutoPressEvent{0};

bool GameOff;
bool Gameover = false;
bool Recover = false;
extern Vector2 getXyPos(long classthis,int index);
extern Touch::touchObj *lastTouchObj;
bool hasEnemyInRange();

static bool isAvatarSelectMode = false;
static int selectedAvatarIndex = -1;
static float avatarCircleRadius = 150.0f;
static float avatarCircleCenterX = 0.0f;
static float avatarCircleCenterY = 0.0f;

static int selectedRadialIndex = -1;
static float radialCircleRadius = 200.0f;
static float radialCircleCenterX = 0.0f;
static float radialCircleCenterY = 0.0f;
Vector2 lastUpLoadPos;
Vector2 targetVelocity[BYTE16];

Vector2 VectorLineStart = {0, 0};
Vector2 VectorLineEnd = {0, 0};
Vector2 VectorLineEnd2 = {0, 0};
Vector2 VectorLineEnd3 = {0, 0};
ImVec2 自身坐标;

bool previousMovingState[BYTE16] = {false};
Vector2 currentPredictionPos[BYTE16] = {{0.0f, 0.0f}};
Vector2 targetPredictionPos[BYTE16] = {{0.0f, 0.0f}};
Vector2 previousDirection[BYTE16] = {{0.0f, 0.0f}};

struct TargetPrediction
{
    Vector2 velocityBuffer[3];
    Vector2 currentPrediction;
    int bufferIndex = 0;
    bool isValid = false;
};
std::array<TargetPrediction, 16> TargetPredictions;

float calculateDirectionAngleDifference(const Vector2& dir1, const Vector2& dir2) {
    if ((dir1.x == 0 && dir1.y == 0) || (dir2.x == 0 && dir2.y == 0)) return 0;

    float angle1 = atan2(dir1.y, dir1.x);
    float angle2 = atan2(dir2.y, dir2.x);

    float diff = std::abs(angle2 - angle1);
    if (diff > M_PI) {
        diff = 2 * M_PI - diff;
    }

    return diff * 180.0f / M_PI;
}

float calculateVectorAngleDifference(const Vector2& v1, const Vector2& v2) {
    if (v1.x == 0 && v1.y == 0) return 0;
    if (v2.x == 0 && v2.y == 0) return 0;

    float dot = v1.x * v2.x + v1.y * v2.y;
    float mag1 = sqrt(v1.x * v1.x + v1.y * v1.y);
    float mag2 = sqrt(v2.x * v2.x + v2.y * v2.y);

    if (mag1 == 0 || mag2 == 0) return 0;

    float cosAngle = dot / (mag1 * mag2);
    cosAngle = std::max(-1.0f, std::min(1.0f, cosAngle));

    return acos(cosAngle) * 180.0f / M_PI;
}

struct SkillVectorInfo {
    bool enabled;
    Vector2 endPoint;
    bool isValid() const {
        return enabled && (endPoint.x != 0 || endPoint.y != 0);
    }
};

float calculatePointToLineDistance(const Vector2& point, const Vector2& lineStart, const Vector2& lineEnd) {

    float lineLength = sqrt((lineEnd.x - lineStart.x) * (lineEnd.x - lineStart.x) +
                           (lineEnd.y - lineStart.y) * (lineEnd.y - lineStart.y));

    if (lineLength < 1e-6f) {
        return 999999.0f;
    }

    float A = lineEnd.y - lineStart.y;
    float B = lineStart.x - lineEnd.x;
    float C = lineEnd.x * lineStart.y - lineStart.x * lineEnd.y;

    float numerator = fabs(A * point.x + B * point.y + C);
    float denominator = sqrt(A * A + B * B);

    return (denominator > 1e-6f) ? numerator / denominator : 999999.0f;
}

void getSkillVectorInfos(SkillVectorInfo skillInfos[3], bool forceAll = false) {
    skillInfos[0] = {Aim.enableSkill1 || forceAll, VectorLineEnd};
    skillInfos[1] = {Aim.enableSkill2 || forceAll, VectorLineEnd2};
    skillInfos[2] = {Aim.enableSkill3 || forceAll, VectorLineEnd3};
}

float calculateMinSkillAngle(const Vector2& selfPos, const Vector2& enemyPos, const Vector2& lineStart, float& outMinAngle, bool forceAllSkills = false) {

    if ((enemyPos.x == 0 && enemyPos.y == 0) || (selfPos.x == enemyPos.x && selfPos.y == enemyPos.y)) {
        outMinAngle = 999999.0f;
        return false;
    }

    SkillVectorInfo skillInfos[3];
    getSkillVectorInfos(skillInfos, forceAllSkills);

    float minAngle = 999999.0f;
    bool hasValidSkill = false;

    Vector2 toTarget = enemyPos - selfPos;

    float targetLength = toTarget.length();
    if (targetLength < 0.001f) {
        outMinAngle = 999999.0f;
        return false;
    }

    for (int i = 0; i < 3; ++i) {
        if (skillInfos[i].isValid()) {

            Vector2 skillDirection = skillInfos[i].endPoint - lineStart;

            float skillLength = skillDirection.length();
            if (skillLength < 0.001f) {
                continue;
            }

            float angle = calculateVectorAngleDifference(toTarget, skillDirection);

            if (angle >= 0.0f && angle <= 180.0f) {
                minAngle = std::min(minAngle, angle);
                hasValidSkill = true;
            }
        }
    }

    outMinAngle = hasValidSkill ? minAngle : 999999.0f;
    return hasValidSkill;
}

bool isXiShiSkill1Active() {
    if (object.SelfId != 523) return false;

    uintptr_t addr1 = 驱动->读取指针(object.selfarray + 0x170);
    if (!addr1) return false;

    uintptr_t addr2 = 驱动->读取指针(addr1 + 0xD8);
    if (!addr2) return false;

    uintptr_t addr3 = 驱动->读取指针(addr2 + 0x150);
    if (!addr3) return false;

    int skillValue = 驱动->读取整数(addr3 + 0x230);
    return skillValue > 0;
}

float calculateMinSkillDistance(const Vector2& enemyPos, const Vector2& lineStart, float& outMinDistance, bool forceAllSkills = false) {

    if (enemyPos.x == 0 && enemyPos.y == 0) {
        outMinDistance = 999999.0f;
        return false;
    }

    SkillVectorInfo skillInfos[3];
    getSkillVectorInfos(skillInfos, forceAllSkills);

    float minDistance = 999999.0f;
    bool hasValidSkill = false;

    for (int i = 0; i < 3; ++i) {
        if (skillInfos[i].isValid()) {
            float distance = calculatePointToLineDistance(enemyPos, lineStart, skillInfos[i].endPoint);

            if (distance < 999999.0f && distance >= 0.0f) {
                minDistance = std::min(minDistance, distance);
                hasValidSkill = true;
            }
        }
    }

    outMinDistance = hasValidSkill ? minDistance : 999999.0f;
    return hasValidSkill;
}

void resetTargetPrediction(int targetIndex) {
    if (targetIndex < 0 || targetIndex >= 16) return;

    TargetPrediction& prediction = TargetPredictions[targetIndex];
    prediction.isValid = false;
    prediction.bufferIndex = 0;
    for (int i = 0; i < 3; i++) {
        prediction.velocityBuffer[i] = Vector2(0, 0);
    }
    prediction.currentPrediction = Vector2(0, 0);
}

bool isTargetFrequentlyChangingDirection(int targetIndex, const Vector2& currentDirection) {
    if (targetIndex < 0 || targetIndex >= 16) return false;

    TargetPrediction& prediction = TargetPredictions[targetIndex];

    float directionMagnitude = sqrt(currentDirection.x * currentDirection.x + currentDirection.y * currentDirection.y);
    if (directionMagnitude < 50.0f) {
        prediction.isValid = false;
        return false;
    }

    prediction.velocityBuffer[prediction.bufferIndex] = currentDirection;
    prediction.bufferIndex = (prediction.bufferIndex + 1) % 3;

    if (!prediction.isValid) {

        bool hasEnoughData = true;
        for (int i = 0; i < 2; i++) {
            Vector2& dir = prediction.velocityBuffer[i];
            float magnitude = sqrt(dir.x * dir.x + dir.y * dir.y);
            if (magnitude < 50.0f) {
                hasEnoughData = false;
                break;
            }
        }

        if (hasEnoughData) {
            prediction.isValid = true;
        } else {
            return false;
        }
    }

    const float MIN_ANGLE_CHANGE = 30.0f;
    const float MAX_ANGLE_CHANGE = 150.0f;
    const int MIN_DIRECTION_CHANGES = 1;
    const float MIN_MAGNITUDE_FOR_DETECTION = 100.0f;

    int directionChanges = 0;
    float totalAngleChange = 0.0f;
    float maxAngleChange = 0.0f;

    for (int i = 0; i < 2; i++) {
        int currentIdx = (prediction.bufferIndex + i) % 3;
        int nextIdx = (prediction.bufferIndex + i + 1) % 3;

        Vector2& dir1 = prediction.velocityBuffer[currentIdx];
        Vector2& dir2 = prediction.velocityBuffer[nextIdx];

        float magnitude1 = sqrt(dir1.x * dir1.x + dir1.y * dir1.y);
        float magnitude2 = sqrt(dir2.x * dir2.x + dir2.y * dir2.y);

        if (magnitude1 < MIN_MAGNITUDE_FOR_DETECTION || magnitude2 < MIN_MAGNITUDE_FOR_DETECTION) {
            continue;
        }

        float angle1 = atan2(dir1.y, dir1.x) * 180.0f / M_PI;
        float angle2 = atan2(dir2.y, dir2.x) * 180.0f / M_PI;

        float angleDiff = angle2 - angle1;

        if (angleDiff > 180.0f) {
            angleDiff -= 360.0f;
        } else if (angleDiff < -180.0f) {
            angleDiff += 360.0f;
        }

        float absAngleDiff = abs(angleDiff);
        totalAngleChange += absAngleDiff;

        if (absAngleDiff > maxAngleChange) {
            maxAngleChange = absAngleDiff;
        }

        if (absAngleDiff > MIN_ANGLE_CHANGE && absAngleDiff < MAX_ANGLE_CHANGE) {
            directionChanges++;
        }
    }

    float directionStability = 0.0f;
    for (int i = 0; i < 3; i++) {
        Vector2& dir = prediction.velocityBuffer[i];
        float magnitude = sqrt(dir.x * dir.x + dir.y * dir.y);
        directionStability += magnitude;
    }
    directionStability /= 3.0f;

    float avgAngleChange = totalAngleChange / 2.0f;

    bool isFrequentlyChanging = false;

    if (directionChanges >= MIN_DIRECTION_CHANGES) {
        isFrequentlyChanging = true;
    }

    if (avgAngleChange > 25.0f) {
        isFrequentlyChanging = true;
    }

    if (maxAngleChange > 60.0f) {
        isFrequentlyChanging = true;
    }

    if (directionStability > 700.0f && totalAngleChange > 40.0f) {
        isFrequentlyChanging = true;
    }

    return isFrequentlyChanging;
}

bool Purify;
int Target;

const std::vector<std::vector<uint64_t>> CHAIN_PATHS = {
    {0x2728, 0x48, 0xC0, 0xF0, 0x108, 0x108, 0x264},
    {0x2728, 0x48, 0xC0, 0xF0, 0x108, 0x108, 0x250},
    {0x5F80, 0x238, 0x480, 0xF0, 0x400, 0x78, 0x90, 0x10, 0x88},
    {0x3BD0, 0x140, 0x960, 0xAB0, 0x530, 0xF0, 0x400, 0x78, 0x90, 0x10, 0x88},
    {0x3BD0, 0x140, 0x970, 0xB68, 0x530, 0xF0, 0x400, 0x78, 0x90, 0x10, 0x88},
    {0x3BD0, 0x140, 0x980, 0x928, 0x530, 0xF0, 0x400, 0x78, 0x90, 0x10, 0x48},
    {0x3BD0, 0x140, 0x990, 0x850, 0x530, 0xF0, 0x400, 0x78, 0x90, 0x10, 0x48}};

char *GetVersion()
{
    char command[256];
    sprintf(command, "dumpsys package com.tencent.tmgp.sgame|grep versionName|sed 's/=/\\n/g'|tail -n 1");
    FILE *file = popen(command, "r");
    if (file == NULL)
    {
        return NULL;
    }
    static char result[512];
    if (fgets(result, sizeof(result), file) == NULL)
    {
        return NULL;
    }
    pclose(file);
    result[strlen(result) - 1] = '\0';
    return result;
}

void DrawInit()
{

    static bool imeihomeInitialized = false;
    if (!imeihomeInitialized)
    {

        srand(static_cast<unsigned int>(time(nullptr)));

        int randomNum = 100000 + (rand() % 900000);
        imeihome = std::to_string(randomNum);
        imeihomeInitialized = true;
    }

    if (Drivermodel == 3)
    {
        进程 = getPID((char *)"com.tencent.tmgp.sgame");
    }
    else if (Drivermodel == 4)
    {
        进程 = getpid((char *)"com.tencent.tmgp.sgame");
    }
    else
    {
        进程 = 驱动->获取进程((char *)"com.tencent.tmgp.sgame");
        驱动->初始化(进程);
    }

    if (进程 <= 0 || 进程 > 65535)
    {
        printf("\n [>]请先启动游戏！\n");
        createAndWriteStatusFile("13.请先启动游戏\n");
        Gamenotstart = 1;
    }
    else
    {
        Gamenotstart = 0;
    }

    if (config.模块获取方式 == 1)
    {
        Core = getModuleBase(进程, (char *)"libGameCore.so");
        Core_bss = getModuleBase(进程, (char *)"libGameCore.so:bss");
        Cppp = getModuleBase(进程, (char *)"libil2cpp.so");
        Cppp_bss = getModuleBase(进程, (char *)"libil2cpp.so:bss");
    }
    else
    {
        // S44: 不再用 S43 老固定偏移 (Core+0x4278000 / Cppp+0xD8B9000) 推 :bss,
        // 模块大小每赛季变, 改成解析 /proc/<pid>/maps 动态拿 [anon:.bss], 与 == 1 分支一致。
        Core = 驱动->获取基址头((char *)"libGameCore.so");
        Core_bss = getModuleBase(进程, (char *)"libGameCore.so:bss");
        Cppp = 驱动->获取基址头((char *)"libil2cpp.so");
        Cppp_bss = getModuleBase(进程, (char *)"libil2cpp.so:bss");
    }
    printf("Core: %p, Core_bss: %p, Cppp: %p, Cppp_bss: %p\n", Core, Core_bss, Cppp, Cppp_bss);
    // ★【链路①模块基址】adb logcat -s Moon-Mem  pid=%d, 模块获取方式=%d
    LOGI("[CHAIN①模块基址] pid=%d 模块获取方式=%d Core=0x%lx Core_bss=0x%lx Cppp=0x%lx Cppp_bss=0x%lx",
         (int)进程, config.模块获取方式,
         (unsigned long)Core, (unsigned long)Core_bss,
         (unsigned long)Cppp, (unsigned long)Cppp_bss);
    if (!Core_bss || !Cppp_bss) {
        LOGE("[CHAIN①模块基址] ✗ BSS 段拿不到! Core_bss=0 或 Cppp_bss=0 → 后面所有链路都会读 0");
    }

    char *version = GetVersion();
    strncpy(g_Version, version ? version : "Unknown Version", sizeof(g_Version) - 1);
    g_Version[sizeof(g_Version) - 1] = '\0';

    int minDim = abs_ScreenX < abs_ScreenY ? abs_ScreenX : abs_ScreenY;
    int maxDim = abs_ScreenX < abs_ScreenY ? abs_ScreenY : abs_ScreenX;

    if (yxpx < yxpy)
    {
        yxpx = minDim;
        yxpy = maxDim;
    }
    else
    {
        yxpy = minDim;
        yxpx = maxDim;
    }

    initialization = true;
}

void WriteGod()
{
    if (Cppp_bss != 0)
    {

        if (Drivermodel == 4)
        {
            wrirteFloat(驱动->读取指针(驱动->读取指针(Cppp_bss + 0x5F80) + 0xB8) + 0x28C, config.God);
        }
        else
        {
            驱动->写入(驱动->读取指针(驱动->读取指针(Cppp_bss + 0x5F80) + 0xB8) + 0x28C, config.God);
        }
    }
}

// 返回 true 仅表示目标链完整且写入请求已发出；底层驱动 API 不提供写入确认。
static bool WriteGodValueIfReady(float value)
{
    if (!驱动 || Cppp_bss == 0)
    {
        return false;
    }

    // S45 上帝链: lil2cpp+0x378bd8 → +0xB8 → +0x0 → +0x18 → +0x88 → +0x38, 再 +0xC/+0x10 (原 0x364C00 失效)
    long p1 = 驱动->读取指针(Cppp_bss + 0x378bd8);
    long p2 = p1 ? 驱动->读取指针(p1 + 0xB8) : 0;
    long p3 = p2 ? 驱动->读取指针(p2) : 0;
    long p4 = p3 ? 驱动->读取指针(p3 + 0x18) : 0;
    long p5 = p4 ? 驱动->读取指针(p4 + 0x88) : 0;
    long addr = p5 ? 驱动->读取指针(p5 + 0x38) : 0;

    if (!addr)
    {
        return false;
    }

    value = value * 10.0f;
    if (Drivermodel == 4)
    {
        wrirteFloat(addr + 0xC, value);
        wrirteFloat(addr + 0x10, value + 4.0f);
    }
    else
    {
        驱动->写入(addr + 0xC, value);
        驱动->写入(addr + 0x10, value + 4.0f);
    }

    return true;
}

void WriteGodValue(float value)
{
    godAutoEnabledForCurrentProcess.store(true, std::memory_order_release);
    (void)WriteGodValueIfReady(value);
}

void Drawline(ImDrawList *Draw)
{
    Draw->AddLine(ImVec2(Hero_coord.X, Hero_coord.Y), ImVec2(Self_coord.X, Self_coord.Y), ImGui::ColorConvertFloat4ToU32(config.color9), 2.0f);
}

void GameDraw(ImDrawList *Draw)
{
    static std::vector<Touch::Device> devices;
    string 设备id = imeihome;
    string gameDataStr = "";
    string character = "";
    string creeps = "";
    string soldier = "";

    string fyt = "";

    static bool found_mapping[BYTE16] = {false};
    static int correct_index[BYTE16] = {-1};
    static int last_tried_index[BYTE16] = {0};

static float Matrix[16];

static long cached_temp_matrix1 = 0;
static long cached_lil2cpp_base = 0;
static uintptr_t cached_自身数据 = 0;

    int dr = 0;

    if (进程 > 0 && Cppp != 0 && Core != 0 && initialization )
    {

        const float baseResolution = 2780.0f;
        const float baseResolutionHeight = 1264.0f;
        const float baseMapOffset = 4820.0f;

        const float widthRatioMap = static_cast<float>(yxpx) / baseResolution;
        const float heightRatioMap = static_cast<float>(yxpy) / baseResolutionHeight;
        const float resolutionRatioMap = sqrt(widthRatioMap * heightRatioMap);
        float resolutionMapOffset = baseMapOffset * resolutionRatioMap;

        const float baseResolutionRefX = 2780.0f;
        const float baseResolutionRefY = 1264.0f;
        const float baseOffsetRef = -5.63f;

        const float widthRatio = static_cast<float>(yxpx) / baseResolutionRefX;
        const float heightRatio = static_cast<float>(yxpy) / baseResolutionRefY;
        const float resolutionRatio = sqrt(widthRatio * heightRatio);
        const float autoOffset = baseOffsetRef * resolutionRatio;

        const static float TXdx = yxpy * 0.020834f;
        const static float mapUp = yxpy * 0.012685f;
        const static float mapAbouto = yxpx * 0.05625f;
        const static float zit = yxpy * 0.042407f;

        const float baseWwraCoeff = 1.574074075f;
        const float baseWwraDivisor = 10.09f;
        const float adaptiveWwraCoeff = baseWwraCoeff * resolutionRatio;
        const float adaptiveWwraDivisor = baseWwraDivisor * resolutionRatio;
        Wwra = yxpy / adaptiveWwraDivisor * (adaptiveWwraCoeff + config.mapinterval * 0.01f);

        if (config.MinimapBox)
        {
            InitMinimapBox();
            DrawMinimapBox(Draw);
        }

        int dr =0;

        object.opop2 = 0;
        object.opop = 0;
        static int prevStartGame = 0;
        static pid_t godAutoPid = 0;
        static uint64_t godAutoCoreBss = 0;
        static uint64_t godAutoCpppBss = 0;
        static bool godAutoApplied = false;
        static unsigned int godAutoFastRetryCount = 0;
        static uint64_t godAutoNextRetryFrame = 0;

        const bool godAutoContextChanged = godAutoPid != 进程 ||
                                            godAutoCoreBss != Core_bss ||
                                            godAutoCpppBss != Cppp_bss;
        if (godAutoContextChanged)
        {
            godAutoPid = 进程;
            godAutoCoreBss = Core_bss;
            godAutoCpppBss = Cppp_bss;
            godAutoApplied = false;
            godAutoFastRetryCount = 0;
            godAutoNextRetryFrame = 0;
        }

        CHAIN_LOG_TICK();
        StartGame = 驱动->读取整数(Core_bss + 0x2F54);
        if (CHAIN_LOG_NOW()) {
            LOGI("[CHAIN②StartGame] frame=%llu Core_bss=0x%lx + 0x2F54 = 0x%lx → StartGame=%d (0=未开局/查Matrix probe)",
                 (unsigned long long)g_chain_frame,
                 (unsigned long)Core_bss, (unsigned long)(Core_bss + 0x2F54), StartGame);
        }

        if (StartGame != 0) {
            long probe_m1 = 驱动->读取指针(Cppp_bss + 0x56B548);
            long probe_m2 = probe_m1 ? 驱动->读取指针(probe_m1 + 0xB8) : 0;
            long probe_m3 = probe_m2 ? 驱动->读取指针(probe_m2 + 0x0) : 0;
            long probe_m4 = probe_m3 ? 驱动->读取指针(probe_m3 + 0x8) : 0;
            float probe_games = probe_m4 ? 驱动->读取浮点数(probe_m4 + 0x128) : 0.0f;
            if (CHAIN_LOG_NOW()) {
                LOGI("[CHAIN③MatrixProbe] Cppp_bss+0x56B548=0x%lx → m1=0x%lx m2(+0xB8)=0x%lx m3(+0x0)=0x%lx m4(+0x8)=0x%lx matVal(+0x128)=%.3f",
                     (unsigned long)(Cppp_bss + 0x56B548),
                     (unsigned long)probe_m1, (unsigned long)probe_m2,
                     (unsigned long)probe_m3, (unsigned long)probe_m4, probe_games);
                if (!probe_m1) LOGE("[CHAIN③MatrixProbe] ✗ m1=0 → Cppp_bss 或 0x56B548 错");
                else if (!probe_m2) LOGE("[CHAIN③MatrixProbe] ✗ m2=0 → +0xB8 链断");
                else if (!probe_m3) LOGE("[CHAIN③MatrixProbe] ✗ m3=0 → +0x0 链断");
                else if (!probe_m4) LOGE("[CHAIN③MatrixProbe] ✗ m4=0 → +0x8 链断");
            }
            if (probe_games != 0.0f) {
                StartGame = 1;
            }
        }

        const bool gameStarted = prevStartGame == 0 && StartGame != 0;
        const bool gameEnded = prevStartGame != 0 && StartGame == 0;

        // 只在归一化后的开局沿布防；进程或 BSS 变更也会在本局重新布防。
        if (gameStarted || godAutoContextChanged)
        {
            godAutoApplied = false;
            godAutoFastRetryCount = 0;
            godAutoNextRetryFrame = g_chain_frame;
        }

        // 目标链未就绪时保留本局机会：前 6 次短间隔探测，之后降频探测，避免每帧访问。
        if (godAutoEnabledForCurrentProcess.load(std::memory_order_acquire) &&
            StartGame != 0 && !godAutoApplied && g_chain_frame >= godAutoNextRetryFrame)
        {
            if (WriteGodValueIfReady(config.God))
            {
                godAutoApplied = true;
                LOGI("[相机自动] 开局写入已发出: value=%.3f pid=%d Core_bss=0x%lx Cppp_bss=0x%lx",
                     config.God, (int)进程, (unsigned long)Core_bss, (unsigned long)Cppp_bss);
            }
            else
            {
                const bool fastRetry = godAutoFastRetryCount < 6;
                if (fastRetry)
                {
                    ++godAutoFastRetryCount;
                }
                godAutoNextRetryFrame = g_chain_frame + (fastRetry ? 15 : 120);
                if (fastRetry)
                {
                    LOGW("[相机自动] 目标链未就绪，保留本局机会: retry=%u/6",
                         godAutoFastRetryCount);
                }
            }
        }

        if (gameEnded) {
            resetMonsterTimers();

            cached_temp_matrix1 = 0;
            cached_自身数据 = 0;
            lastUpLoadPos.zero();
            skillPressAny.store(false, std::memory_order_release);
            mindex = Target = -1;
            AimTarget = 0;

            godAutoApplied = false;
            godAutoFastRetryCount = 0;
            godAutoNextRetryFrame = 0;
            for (int i = 0; i < BYTE16; ++i) {
                lastValidEnemyCoord[i] = EnemyCoordCacheValue{};
                lastValidEnemyAddress[i] = 0;
                lastValidEnemyCoordAt[i] = std::chrono::steady_clock::time_point{};
            }
        }
        prevStartGame = StartGame;

        if (StartGame != 0)
        {

            if (cached_lil2cpp_base != Cppp_bss) {
                cached_temp_matrix1 = 0;
                cached_自身数据 = 0;
                cached_lil2cpp_base = Cppp_bss;
            }
            if (!cached_temp_matrix1) {
                cached_temp_matrix1 = 驱动->读取指针(Cppp_bss + 0x56B548);
            }

            long temp_matrix2 = 驱动->读取指针(cached_temp_matrix1 + 0xB8);
            long temp_matrix3 = 驱动->读取指针(temp_matrix2 + 0x0);
            long temp_matrix4 = 驱动->读取指针(temp_matrix3 + 0x8);
            Matrixindex.MatrixAddress = temp_matrix4 + 0x128;

            isGames = 驱动->读取浮点数(Matrixindex.MatrixAddress);

            if (CHAIN_LOG_NOW()) {
                LOGI("[CHAIN④Matrix实战链] m1=0x%lx m2(+0xB8)=0x%lx m3(+0x0)=0x%lx m4(+0x8)=0x%lx valAddr(+0x128)=0x%lx isGames=%.3f → foeComp=%d",
                     (unsigned long)cached_temp_matrix1, (unsigned long)temp_matrix2,
                     (unsigned long)temp_matrix3, (unsigned long)temp_matrix4,
                     (unsigned long)Matrixindex.MatrixAddress, isGames,
                     (isGames > 0 ? 2 : 1));
                if (!cached_temp_matrix1) LOGE("[CHAIN④Matrix实战链] ✗ m1=0");
                else if (!temp_matrix2) LOGE("[CHAIN④Matrix实战链] ✗ m2=0 (+0xB8 链断)");
                else if (!temp_matrix3) LOGE("[CHAIN④Matrix实战链] ✗ m3=0 (+0x0 链断)");
                else if (!temp_matrix4) LOGE("[CHAIN④Matrix实战链] ✗ m4=0 (+0x8 链断)");
            }

            foeComp = isGames > 0 ? 2 : 1;
            MyComp = isGames > 0 ? 1 : 2;
            rientation = foeComp == 1 ? -1 : 1;

            if (!isAimDown)
            {
                AimTarget = 0;
                mindex = Target = -1;

                for (int i = 0; i < 16; i++) {
                    resetTargetPrediction(i);
                }
            }

            minAngle = Aim.angle;
            small_hp = small_dist = 0;

            float small_screen_dist = 999999.0f;

            for (int i = 0; i < 16; i++)
            {
                Matrixindex.matrix[i] = 驱动->读取浮点数(Matrixindex.MatrixAddress + i * 4);
            }

            long gameRoot_ = 驱动->读取指针(Core_bss + 0x2538);
            long gameL1_  = gameRoot_ ? 驱动->读取指针(gameRoot_ + 0x3D0) : 0;
            int Number = gameL1_ ? 驱动->读取整数(gameL1_ + 0x40 + 0x1C) : 0;
            if (CHAIN_LOG_NOW()) {
                LOGI("[CHAIN⑤Game英雄根链] Core_bss+0x2538=0x%lx gameRoot=0x%lx L1(+0x3D0)=0x%lx Number(L1+0x40+0x1C)=%d",
                     (unsigned long)(Core_bss + 0x2538),
                     (unsigned long)gameRoot_, (unsigned long)gameL1_, Number);
                if (!gameRoot_) LOGE("[CHAIN⑤Game英雄根链] ✗ gameRoot=0 → Core_bss 错或 0x2538 错");
                else if (!gameL1_) LOGE("[CHAIN⑤Game英雄根链] ✗ L1=0 → +0x3D0 链断");
                else if (Number == 0) LOGW("[CHAIN⑤Game英雄根链] Number=0 (未开局/分路未刷新, 不算 bug)");
            }

            if (!cached_自身数据) {
                // S45 正式服: 人机地址链 lil2cpp + 0x391718 → +0xB8 → +0x0 = 局内数据,
                // 局内数据 + 0x48 = 自身数据(hostPlayer)。
                long jn1_ = 驱动->读取指针(cached_lil2cpp_base + 0x391718);
                long jn2_ = jn1_ ? 驱动->读取指针(jn1_ + 0xB8) : 0;
                uintptr_t 局内数据_tmp = jn2_ ? (uintptr_t)驱动->读取指针(jn2_ + 0x0) : 0;
                if (局内数据_tmp) {
                    cached_自身数据 = 驱动->读取指针(局内数据_tmp + 0x48);
                }
                if (CHAIN_LOG_NOW()) {
                    LOGI("[CHAIN⑥人机地址链] Cppp_bss+0x391718=0x%lx jn1=0x%lx jn2(+0xB8)=0x%lx 局内数据(+0x0)=0x%lx →自身数据(+0x48)=0x%lx",
                         (unsigned long)(cached_lil2cpp_base + 0x391718),
                         (unsigned long)jn1_, (unsigned long)jn2_,
                         (unsigned long)局内数据_tmp,
                         (unsigned long)cached_自身数据);
                    if (!jn1_) LOGE("[CHAIN⑥人机地址链] ✗ jn1=0 (cppp_bss 错或 0x391718 错)");
                    else if (!jn2_) LOGE("[CHAIN⑥人机地址链] ✗ jn2=0 (+0xB8 链断)");
                    else if (!局内数据_tmp) LOGE("[CHAIN⑥人机地址链] ✗ 局内数据=0 (+0x0 链断)");
                    else if (!cached_自身数据) LOGE("[CHAIN⑥人机地址链] ✗ 自身数据=0 (+0x48 链断)");
                }
            }
            uintptr_t 自身数据 = cached_自身数据;

            float closestEnemyDistance = 99999.0f;

            struct PlayerInfo {
                int heroId;
                int campId;
                int botLevel;
                bool isBot;
                ImTextureID avatar;
            };
         std::vector<PlayerInfo> playerInfoList;

            S43Export::FrameBegin();

            for (int i = 0; i < Number; i++)
            {
                ImTextureID handId;

                config.distance[i] = 0;
                Predictions[i].zero();

                // S45 正式服: 英雄链 (Core_bss+0x2FB8)+数组0x118 + i*0x18 → +0x68
                long selfL1_ = 驱动->读取指针(Core_bss + 0x2FB8);
                long heroArr_ = selfL1_ ? selfL1_ + 0x118 : 0;
                object.Heroaddr[i] = heroArr_ ? 驱动->读取指针(驱动->读取指针(heroArr_ + i * 0x18) + 0x68) : 0;
                if (i == 0 && CHAIN_LOG_NOW()) {
                    LOGI("[CHAIN⑦英雄链] Core_bss+0x2FB8=0x%lx +数组0x118 slot=0x%lx +0x68=Heroaddr[0]=0x%lx (S45正式服 0x118/0x18/0x68)",
                         (unsigned long)selfL1_, (unsigned long)(heroArr_ + i * 0x18),
                         (unsigned long)object.Heroaddr[i]);
                    if (!object.Heroaddr[i]) LOGE("[CHAIN⑦英雄链] ✗ Heroaddr[0]=0 → 链路某节断,看上一行哪个=0");
                }

                // S44: self_root 0x28A8→0x2FB8, 第三级 0xC8→0xe0 (QY/AMA 实测 selfId=531 镜)
                long selfL2_ = selfL1_ ? 驱动->读取指针(selfL1_ + 0x48) : 0;
                object.selfarray = selfL2_ ? 驱动->读取指针(selfL2_ + 0xe0) : 0;
                if (i == 0 && CHAIN_LOG_NOW()) {
                    LOGI("[CHAIN⑧selfarray] Core_bss+0x2FB8=0x%lx L1=0x%lx +0x48=0x%lx +0xe0=selfarray=0x%lx (S44=0x2FB8/0x48/0xe0)",
                         (unsigned long)(Core_bss + 0x2FB8),
                         (unsigned long)selfL1_, (unsigned long)selfL2_,
                         (unsigned long)object.selfarray);
                    if (!selfL1_) LOGE("[CHAIN⑧selfarray] ✗ L1=0 (Core_bss 或 0x2FB8 错)");
                    else if (!selfL2_) LOGE("[CHAIN⑧selfarray] ✗ L2=0 (+0x48 链断)");
                    else if (!object.selfarray) LOGE("[CHAIN⑧selfarray] ✗ selfarray=0 (+0xe0 链断)");
                }

                int plaerId = 驱动->读取整数(object.Heroaddr[i] + 0x50);

                object.SelfVisual = 驱动->读取整数(驱动->读取指针(驱动->读取指针(object.selfarray + 0x280) + 0x68) + (foeComp == 1 ? 0x18 : 0x38)); // S45正式服 视野第二层0x280/第三层0x68

                object.camp[i] = 驱动->读取整数(object.Heroaddr[i] + 0x5C);

                 bool isBot = false;

                object.SelfId = 驱动->读取整数(object.selfarray + 0x50); // S45正式服: 人物ID 0x50 (参考: Id=read(bingxiang6+0x50))

                {
                    long selfHpBase = 驱动->读取指针(object.selfarray + 0x188);
                    object.SelfHp = 驱动->读取整数(selfHpBase + 0xB8) / 8192; // S44: 自身血量定点 +0xB8/8192 (与 QY readHeroHpCn 一致)
                }

                object.SelfSkill = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray + 0x170) + 0x150) + 0xF8) + 0x3C) / 8192000;
                object.SelfSkillId = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray + 0x170) + 0x150) + 0xE0) + 0x10);

                long ZMX1 = 0;
                long ZMX2 = 0;
                long ZMX3 = 0;

                if (Aim.Start)
                {
                    bool manualTriggerActive = !Aim.aimAutoDetect && isAimDown;
                    if (Aim.select_mode == 4 && !manualTriggerActive && (Aim.enableSkill1 || Aim.enableSkill2 || Aim.enableSkill3))
                    {

                        if (Aim.enableSkill1)
                        {
                            ZMX1 = 驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(自身数据 + 0x1C0) + 0x28) + 0x28) + 0x20) + 0x110);
                        }
                        if (Aim.enableSkill2)
                        {
                            ZMX2 = 驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(自身数据 + 0x1C0) + 0x28) + 0x28) + 0x28) + 0x110);
                        }
                        if (Aim.enableSkill3)
                        {
                            ZMX3 = 驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(自身数据 + 0x1C0) + 0x28) + 0x28) + 0x30) + 0x110);
                        }
                    }
                    else
                    {

                        ZMX1 = 驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(自身数据 + 0x1C0) + 0x28) + 0x28) + 0x20) + 0x110);
                        ZMX2 = 驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(自身数据 + 0x1C0) + 0x28) + 0x28) + 0x28) + 0x110);
                        ZMX3 = 驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(自身数据 + 0x1C0) + 0x28) + 0x28) + 0x30) + 0x110);
                    }
                }

                bool skill1Pressed = false, skill2Pressed = false, skill3Pressed = false;
                if (ZMX1 != 0) {
                    int v1_a4 = 驱动->读取整数(ZMX1 + 0xA4);
                    int v1_a8 = 驱动->读取整数(ZMX1 + 0xA8);
                    skill1Pressed = (v1_a4 == 0 && v1_a8 == 0);
                }
                if (ZMX2 != 0) {
                    int v2_a4 = 驱动->读取整数(ZMX2 + 0xA4);
                    int v2_a8 = 驱动->读取整数(ZMX2 + 0xA8);
                    skill2Pressed = (v2_a4 == 0 && v2_a8 == 0);
                }
                if (ZMX3 != 0) {
                    int v3_a4 = 驱动->读取整数(ZMX3 + 0xA4);
                    int v3_a8 = 驱动->读取整数(ZMX3 + 0xA8);
                    skill3Pressed = (v3_a4 == 0 && v3_a8 == 0);
                }
                const bool skillPressedNow =
                    skill1Pressed || skill2Pressed || skill3Pressed;
                const bool skillPressedBefore =
                    skillPressAny.load(std::memory_order_relaxed);
                skillPressAny.store(skillPressedNow, std::memory_order_release);
                if (!skillPressedBefore && skillPressedNow) {
                    aimAutoPressEvent.fetch_add(1, std::memory_order_release);
                }

                if (i == 0) {

                    long _L1 = 驱动->读取指针(自身数据 + 0x1C0);
                    long _L2 = _L1 ? 驱动->读取指针(_L1 + 0x28) : 0;
                    long _L3 = _L2 ? 驱动->读取指针(_L2 + 0x28) : 0;
                    long _D1 = _L3 ? 驱动->读取指针(_L3 + 0x20) : 0;
                    long _D2 = _L3 ? 驱动->读取指针(_L3 + 0x28) : 0;
                    long _D3 = _L3 ? 驱动->读取指针(_L3 + 0x30) : 0;
                    int v1a4=0,v1a8=0,v2a4=0,v2a8=0,v3a4=0,v3a8=0;
                    if (ZMX1) { v1a4=驱动->读取整数(ZMX1+0xA4); v1a8=驱动->读取整数(ZMX1+0xA8); }
                    if (ZMX2) { v2a4=驱动->读取整数(ZMX2+0xA4); v2a8=驱动->读取整数(ZMX2+0xA8); }
                    if (ZMX3) { v3a4=驱动->读取整数(ZMX3+0xA4); v3a8=驱动->读取整数(ZMX3+0xA8); }

                }

                if (Aim.select_mode == 4)
                {

                    bool forceAllSkills = !Aim.aimAutoDetect && isAimDown;

                    if ((Aim.enableSkill1 || forceAllSkills) && ZMX1 != 0)
                    {
                        object.SelfVectorX = 驱动->读取浮点数(ZMX1 + 0xDC) * 1000;
                        object.SelfVectorY = 驱动->读取浮点数(ZMX1 + 0xE4) * 1000;
                    }
                    else
                    {
                        object.SelfVectorX = 0;
                        object.SelfVectorY = 0;
                    }

                    if ((Aim.enableSkill2 || forceAllSkills) && ZMX2 != 0)
                    {
                        object.SelfVectorX2 = 驱动->读取浮点数(ZMX2 + 0xDC) * 1000;
                        object.SelfVectorY2 = 驱动->读取浮点数(ZMX2 + 0xE4) * 1000;
                    }
                    else
                    {
                        object.SelfVectorX2 = 0;
                        object.SelfVectorY2 = 0;
                    }

                    if ((Aim.enableSkill3 || forceAllSkills) && ZMX3 != 0)
                    {
                        object.SelfVectorX3 = 驱动->读取浮点数(ZMX3 + 0xDC) * 1000;
                        object.SelfVectorY3 = 驱动->读取浮点数(ZMX3 + 0xE4) * 1000;
                    }
                    else
                    {
                        object.SelfVectorX3 = 0;
                        object.SelfVectorY3 = 0;
                    }
                }

                Summoner = PlayerCharacter(object.SelfId);

                object.SelfSpace1 = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray + 0x170) + 0xD8) + 0xF8) + 0x3C) / 8192000;
                object.SelfSpace2 = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray + 0x170) + 0xF0) + 0xF8) + 0x3C) / 8192000;
                object.SelfSpace3 = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray + 0x170) + 0x108) + 0xF8) + 0x3C) / 8192000;

                object.ownstate = 驱动->读取整数(驱动->读取指针(驱动->读取指针(object.selfarray + 0x128)+0x108)+0x270);

                if (object.SelfId == 531)
                {
                    // S44: 西施(531)换位次数末端偏移 0x1A8→0x1D4 (QY 注释 selfId==531 实测)
                    Flyingobj.frequency = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray + 0x170) + 0x120) + 0x1A0) + 0x1D4);
                    Flyingobj.state = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray + 0x170) + 0x108) + 0x1A0) + 0x48);
                    Flyingobj.stateN = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray + 0x170) + 0x108) + 0x1A0) + 0x1B0);

                }

                {
                    // S44 self 坐标 = QY readHeroCoordPlain + tryReadPlainCoord 同款(两层 deref + 兜底)
                    long _sp1 = 驱动->读取指针(object.selfarray + 0x268);
                    long _sp2 = _sp1 ? 驱动->读取指针(_sp1 + 0x10) : 0;
                    long _spc = _sp2 ? 驱动->读取指针(_sp2 + 0x0) : 0;
                    long _splain = _spc ? 驱动->读取指针(_spc + 0x60) : 0;

                    int _sx = 0, _sy = 0;
                    bool _sok = false;
                    if (_splain) {
                        _sx = 驱动->读取整数(_splain);
                        _sy = 驱动->读取整数(_splain + 0x8);
                        if (_sx != 0 && _sy != 0 &&
                            _sx > -500000 && _sx < 500000 &&
                            _sy > -500000 && _sy < 500000) {
                            _sok = true;
                        }
                    }
                    if (!_sok && _spc) {
                        _sx = 驱动->读取整数(_spc + 0x60);
                        _sy = 驱动->读取整数(_spc + 0x60 + 0x8);
                        if (_sx != 0 && _sy != 0 &&
                            _sx > -500000 && _sx < 500000 &&
                            _sy > -500000 && _sy < 500000) {
                            _sok = true;
                        }
                    }
                    coord.SelfX = _sok ? (float)_sx : 0.f;
                    coord.SelfY = _sok ? (float)_sy : 0.f;
                }
                自身坐标 = ImVec2(coord.SelfX, coord.SelfY);

                localplayerCamp = 驱动->读取整数(object.selfarray + 0x5C);

                if (localplayerCamp == 2)
                {
                    localplayerCamp = Aim.Leftport ? 1 : -1;
                }
                else if (Aim.Leftport)
                {
                    localplayerCamp = -1;
                }

                if (object.SelfVisual == 257 && config.Visionexposure)
                {
                    const float centerX = abs_ScreenX * 0.5f;
                    const float centerY = abs_ScreenY * 0.5f;
                    const float yOffset = config.exposedY * 100;

                    if (config.exposedstyle == 0)
                    {

                        Draw->AddImage((ImTextureID)noSafe_iconVk.DS,
                                       {centerX - 60, centerY - 355 + yOffset},
                                       {centerX + 60, centerY - 300 + yOffset});

                        const char *text = "暴露";
                        auto textSize = ImGui::CalcTextSize(text, 0, 35);
                        Draw->AddText(NULL, TXdx * 1.2,
                                      {centerX - (textSize.x * 0.5f) - 5, centerY - 330 - (textSize.y * 0.5f) + yOffset},
                                      ImGui::ColorConvertFloat4ToU32(config.color11), text);
                    }
                    else
                    {

                        const char *text = "【暴露】";
                        auto textSize = ImGui::CalcTextSize(text, 0, 35);
                        Draw->AddText(NULL, TXdx * 1.2,
                                      {centerX - (textSize.x * 0.5f) - 5, centerY - 330 - (textSize.y * 0.5f) + yOffset},
                                      ImGui::ColorConvertFloat4ToU32(config.color11), text);
                    }
                }

                if (shouldShowAimStatus() && config.版本控制 == 0)
                {
                    const float centerX = abs_ScreenX * 0.5f;
                    const float centerY = abs_ScreenY * 0.05f;

                    const char *aimStatusText = Aim.Start ? "【自瞄开启】" : "【自瞄关闭】";
                    ImVec4 aimStatusColor = Aim.Start ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) :
                                                ImVec4(1.0f, 0.0f, 0.0f, 1.0f);

                    auto aimTextSize = ImGui::CalcTextSize(aimStatusText, 0, TXdx * 1.5f);

                    ImVec2 textPos = ImVec2(centerX - (aimTextSize.x * 0.5f), centerY - (aimTextSize.y * 0.5f));

                    Draw->AddText(NULL, TXdx * 1.5f, textPos, ImGui::ColorConvertFloat4ToU32(aimStatusColor), aimStatusText);

                    ImVec2 mousePos = ImGui::GetMousePos();
                    static bool wasClicked = false;

                    bool isMouseInTextArea = (mousePos.x >= textPos.x && mousePos.x <= textPos.x + aimTextSize.x &&
                                              mousePos.y >= textPos.y && mousePos.y <= textPos.y + aimTextSize.y);

                    if (isMouseInTextArea && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
                    {
                        if (!wasClicked)
                        {

                            Aim.Start = !Aim.Start;
                            wasClicked = true;
                        }
                    }

                    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
                    {
                        wasClicked = false;
                    }

                }

                const Vector2A selfPos(coord.SelfX, coord.SelfY);
                const ImColor rangeColor(255, 0, 0, 255);

                if (config.behead && config.Displayrange)
                {
                    范围圈(selfPos, rangeColor, config.Killdistance, 2.5f);
                }
                if (config.Wildiscipline && config.Wildisciplineange)
                {
                    范围圈(selfPos, rangeColor, config.Punishment, 2.5f);
                }
                if (config.purification && config.purificationange)
                {
                    范围圈(selfPos, rangeColor, config.purdistance, 2.5f);
                }
                if (Aim.Start && Aim.scope)
                {
                    范围圈(selfPos, rangeColor, Aim.distance, 2.5f);
                }

                if (Aim.Start && !Aim.aimAutoDetect && 悬浮窗)
                {
                    ImVec2 trigCenter(Aim.TriggerpositionX, Aim.TriggerpositionY);
                    float trigRadius = Aim.TriggerSize;
                    auto* fgDraw = ImGui::GetForegroundDrawList();

                    ImU32 circleColor;
                    float thickness = 2.0f;
                    if (isAimDown) {
                        circleColor = IM_COL32(0, 255, 80, 180);
                        thickness = 2.5f;
                    } else if (hasEnemyInRange()) {
                        circleColor = IM_COL32(255, 160, 30, 180);
                    } else {
                        circleColor = IM_COL32(150, 150, 150, 100);
                    }
                    fgDraw->AddCircle(trigCenter, trigRadius, circleColor, 48, thickness);
                }

                if (Aim.Start && Aim.select_mode == 5)
                {
                    DrawAvatarSelectionCircle(Draw);
                }

                if (Aim.Start && Aim.select_mode == 6)
                {
                    DrawRadialSelectionWheel(Draw);
                }

                SelfCoor(coord);

                if (Aim.Start && (object.SelfVectorX != 0 || object.SelfVectorY != 0 || object.SelfVectorX2 != 0 || object.SelfVectorY2 != 0 || object.SelfVectorX3 != 0 || object.SelfVectorY3 != 0))
                {

                    const float vectorLength = Aim.distance;

                    VectorLineStart = Vector2(Self_coord.X, Self_coord.Y);
                    VectorLineEnd = Vector2(0, 0);
                    VectorLineEnd2 = Vector2(0, 0);
                    VectorLineEnd3 = Vector2(0, 0);

                    if (Aim.select_mode == 4)
                    {
                        bool forceAllSkills = !Aim.aimAutoDetect && isAimDown;

                        if ((Aim.enableSkill1 || forceAllSkills) && (object.SelfVectorX != 0 || object.SelfVectorY != 0))
                        {
                            float vectorAngle = atan2(object.SelfVectorY, object.SelfVectorX);
                            struct Coord vectorEndCoord;
                            vectorEndCoord.SelfX = coord.SelfX + cos(vectorAngle) * vectorLength;
                            vectorEndCoord.SelfY = coord.SelfY + sin(vectorAngle) * vectorLength;
                            struct Coord VectorEnd_coord = SelfCalMatrixMem(vectorEndCoord, Matrixindex.matrix);
                            VectorEnd_coord.X = VectorEnd_coord.X + config.EntityX;
                            VectorEnd_coord.Y = VectorEnd_coord.Y + config.EntityY;
                            VectorLineEnd = Vector2(VectorEnd_coord.X, VectorEnd_coord.Y);
                        }

                        if ((Aim.enableSkill2 || forceAllSkills) && (object.SelfVectorX2 != 0 || object.SelfVectorY2 != 0))
                        {
                            float vectorAngle2 = atan2(object.SelfVectorY2, object.SelfVectorX2);
                            struct Coord vectorEndCoord2;
                            vectorEndCoord2.SelfX = coord.SelfX + cos(vectorAngle2) * vectorLength;
                            vectorEndCoord2.SelfY = coord.SelfY + sin(vectorAngle2) * vectorLength;
                            struct Coord VectorEnd_coord2 = SelfCalMatrixMem(vectorEndCoord2, Matrixindex.matrix);
                            VectorEnd_coord2.X = VectorEnd_coord2.X + config.EntityX;
                            VectorEnd_coord2.Y = VectorEnd_coord2.Y + config.EntityY;
                            VectorLineEnd2 = Vector2(VectorEnd_coord2.X, VectorEnd_coord2.Y);
                        }

                        if ((Aim.enableSkill3 || forceAllSkills) && (object.SelfVectorX3 != 0 || object.SelfVectorY3 != 0))
                        {

                            float vectorAngle3 = atan2(object.SelfVectorY3, object.SelfVectorX3);

                            struct Coord vectorEndCoord3;
                            vectorEndCoord3.SelfX = coord.SelfX + cos(vectorAngle3) * vectorLength;
                            vectorEndCoord3.SelfY = coord.SelfY + sin(vectorAngle3) * vectorLength;

                            struct Coord VectorEnd_coord3 = SelfCalMatrixMem(vectorEndCoord3, Matrixindex.matrix);
                            VectorEnd_coord3.X = VectorEnd_coord3.X + config.EntityX;
                            VectorEnd_coord3.Y = VectorEnd_coord3.Y + config.EntityY;
                            VectorLineEnd3 = Vector2(VectorEnd_coord3.X, VectorEnd_coord3.Y);
                        }
                    }

                }

                if (object.Heroaddr[i] == object.selfarray) continue;

                if (object.camp[i] == foeComp)
                {
                    bool enemyCoordValid = false;
                    // S44 ★ 敌方明文坐标 = QY tryReadPlainCoord 同款(两层 deref + 兜底)
                    {
                        long _p1 = 驱动->读取指针(object.Heroaddr[i] + 0x268);
                        long _p2 = _p1 ? 驱动->读取指针(_p1 + 0x10) : 0;
                        long _pc = _p2 ? 驱动->读取指针(_p2 + 0x0) : 0;

                        int _cx = 0, _cy = 0;
                        bool _ok = false;
                        if (_pc) {
                            long _plain = 驱动->读取指针(_pc + 0x60);
                            if (_plain) {
                                _cx = 驱动->读取整数(_plain);
                                _cy = 驱动->读取整数(_plain + 0x8);
                                if ((_cx != 0 || _cy != 0) &&
                                    _cx > -500000 && _cx < 500000 &&
                                    _cy > -500000 && _cy < 500000) {
                                    _ok = true;
                                }
                            }
                            if (!_ok) {
                                _cx = 驱动->读取整数(_pc + 0x60);
                                _cy = 驱动->读取整数(_pc + 0x60 + 0x8);
                                if ((_cx != 0 || _cy != 0) &&
                                    _cx > -500000 && _cx < 500000 &&
                                    _cy > -500000 && _cy < 500000) {
                                    _ok = true;
                                }
                            }
                        }
                        const auto coordNow = std::chrono::steady_clock::now();
                        if (_ok) {
                            coord.X = (float)_cx;
                            coord.Y = (float)_cy;
                            lastValidEnemyCoord[i].X = coord.X;
                            lastValidEnemyCoord[i].Y = coord.Y;
                            lastValidEnemyAddress[i] = (uintptr_t)object.Heroaddr[i];
                            lastValidEnemyCoordAt[i] = coordNow;
                            enemyCoordValid = true;
                        } else if (lastValidEnemyAddress[i] == (uintptr_t)object.Heroaddr[i] &&
                                   coordNow - lastValidEnemyCoordAt[i] <= std::chrono::milliseconds(180) &&
                                   (lastValidEnemyCoord[i].X != 0.0f || lastValidEnemyCoord[i].Y != 0.0f)) {
                            coord.X = lastValidEnemyCoord[i].X;
                            coord.Y = lastValidEnemyCoord[i].Y;
                            enemyCoordValid = true;
                        } else {
                            coord.X = 0.0f;
                            coord.Y = 0.0f;
                        }
                    }

                    object.visual[i] = 驱动->读取整数(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x280) + 0x68) + (foeComp == 1 ? 0x38 : 0x18)); // S45正式服 视野第二层0x280/第三层0x68

                        object.Id[i] = 驱动->读取整数(object.Heroaddr[i] + 0x50); // S45正式服: 人物ID 0x50 (参考: Id=read(bingxiang6+0x50), 去掉旧链-0x1A0)

                    if (object.Id[i] == 169)
                    {
                        object.FxwId = 驱动->读取整数(object.Heroaddr[i] + 0x60);
                    }

                    object.TB4 = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0x150) + 0xC8) + 0x10);
                    object.castle = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0x168) + 0x168) + 0x20);
                    object.heroVectorX[i] = 驱动->读取整数(驱动->读取指针(object.Heroaddr[i] + 0x140) + 0xDC); // S44: 0xF4->0xDC 朝向X
                    object.heroVectorY[i] = 驱动->读取整数(驱动->读取指针(object.Heroaddr[i] + 0x140) + 0xE4); // S44: 0xFC->0xE4 朝向Y

                    {
                        long heroHpBase = 驱动->读取指针(object.Heroaddr[i] + 0x188);

                            object.Hp[i] = 驱动->读取整数(heroHpBase + 0xC0); // S44: 英雄当前血量 R(Heroaddr[i]+0x188)+0xC0 (QY 同款)

                        object.MaxHp = 驱动->读取整数(heroHpBase + 0xC8); // S44: 0xB0->0xC8 英雄最大血量
                    }

                    object.state[i] = 驱动->读取整数(驱动->读取指针(object.Heroaddr[i] + 0x140) + 0x100); // S44: 0x118->0x100 移动状态(65536=移动中)

                    if (object.Id[i] == 548)
                    {
                        object.state[i] = 驱动->读取整数(驱动->读取指针(object.Heroaddr[i] + 0x140) + 0x11C);
                    }

                    object.Displacement[i] = 驱动->读取整数(object.Heroaddr[i] - 0x33C); // S44: -0x43C->-0x33C 位移状态(=1 位移中)
                    targetVelocity[i] = getXyPos(object.Heroaddr[i],object.Id[i]);
                    object.speed[i] = 驱动->读取整数(驱动->读取指针(object.Heroaddr[i] + 0x140) + 0xC0) / 8192; // S44: 0xD8->0xC0 移速 i32/8192

                    {
                        int32_t rawS1 = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0xD8 ) + 0xF8) + 0x3C);
                        int32_t rawS2 = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0xF0 ) + 0xF8) + 0x3C);
                        int32_t rawS3 = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0x108) + 0xF8) + 0x3C);
                        int32_t rawS4 = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0x120) + 0xF8) + 0x3C);
                        int32_t rawSm = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0x150) + 0xF8) + 0x3C);
                        object.Space1 = rawS1 / 8192000;
                        object.Space2 = rawS2 / 8192000;
                        object.Space3 = rawS3 / 8192000;
                        object.Space4 = rawS4 / 8192000;
                        object.Skill  = rawSm / 8192000;
                    }

                    object.Space1Times = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0xD8) + 0xF8) + 0xD8) ;
                    object.Space2Times = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0xF0) + 0xF8) + 0xD8) ;
                    object.Space3Times = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0x108) + 0xF8) + 0xD8);
                    object.Space4Times = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0x120) + 0xF8) + 0xD8);

                    object.Space3Max = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.Heroaddr[i] + 0x170) + 0x108) + 0x150) + 0xE0) / 8192000; // S44: maxCD 子链 +0xF8/+0x44 → +0x150/+0xE0 (对齐 QY)

                    Percentblood = object.MaxHp > 0 ? object.Hp[i] * 100 / object.MaxHp : 0;

                    if (object.Hp[i] > 0 && enemyCoordValid)
                    {
                        config.distance[i] = distanceHighPrecision(coord);
                    }
                    else
                    {
                        config.distance[i] = 0;
                        Coord[i].X = 0.0f;
                        Coord[i].Y = 0.0f;
                        if (object.Hp[i] <= 0) {
                            lastValidEnemyCoord[i] = EnemyCoordCacheValue{};
                            lastValidEnemyAddress[i] = 0;
                            lastValidEnemyCoordAt[i] = std::chrono::steady_clock::time_point{};
                        }
                        resetTargetPrediction(i);
                    }

                    if (object.camp[i] == foeComp && object.Hp[i] > 0 && config.distance[i] > 0)
                    {
                        if (config.distance[i] < closestEnemyDistance)
                        {
                            closestEnemyDistance = config.distance[i];
                        }
                    }

                    if (!enemyCoordValid) {
                        continue;
                    }

                    const float mapScale = rientation * Wwra / 50000.0f;
                    MapPos.coord.MapX = coord.X * mapScale + Wwra + (config.Txabout * 100) + mapAbouto;
                    MapPos.coord.MapY = coord.Y * mapScale * -1 + Wwra + (config.Txupdown * 100) + mapUp;

                    coord = smoothPosition(i, coord.X, coord.Y, prevPosX, prevPosY);
                    Coord[i].X = coord.X;
                    Coord[i].Y = coord.Y;
                    HeroCoor(coord);
                    dr++;

                    S43Export::PushActor(
                        i,
                        (uint64_t)object.Heroaddr[i],
                         0,
                         object.camp[i],
                         object.Id[i],
                         (int32_t)coord.X,
                         (int32_t)coord.Y,
                         object.Hp[i],
                         true,
                         false,
                         (uint8_t)object.visual[i],
                         (object.Hp[i] > 0),
                         object.speed[i]
                    );

                    if (object.Id[i] == 225)
                    {
                        handId = HeadPortraitVK[225].DS;
                    }
                    else if (object.Id[i] > 100 && object.Id[i] < 600)
                    {
                        handId = 内存图片集合[object.Id[i]];
                    }
                    else
                    {
                        handId = 内存图片集合[object.Id[i] == 621 ? 113 : 150];
                    }

                    if (coord.X != 0 && coord.Y != 0 && object.Hp[i] > 0)
                    {

                        if (config.MinimapEntityjudgment == 1 && object.visual[i] == 257)
                        {

                        }
                        else
                        {

                            DrawavatarClamped(Draw, handId, MapPos.coord.MapX, MapPos.coord.MapY, object.Id[i], TXdx);

                            if (config.Pattern)
                            {
                                DrawArcBloodClamped(Draw, MapPos.coord.MapX, MapPos.coord.MapY, object.Hp[i], object.MaxHp, object.visual[i], TXdx);
                            }
                        }

                        if (config.Ray && (config.distance[i] / 1000) < config.RayDistance && object.SelfHp > 0)
                        {
                            Drawray(Draw);
                        }

                        if (config.Box)
                        {
                            DrawBox(Draw, object.Id[i], handId, object.Hp[i], object.MaxHp, object.visual[i], i, Target,false);
                        }

                        if (config.Entity)
                        {
                            Drawentity(Draw, object.Id[i], handId, object.Hp[i], object.MaxHp, TXdx, object.visual[i]);
                        }

                        if (config.Home && object.castle == 1)
                        {
                            DrawBackClamped(Draw, (ImTextureID)HC_iconVk.DS, ImVec2(MapPos.coord.MapX, MapPos.coord.MapY), TXdx + 14, TXdx);
                        }

                        if (config.Panel)
                        {
                            if (config.Panelstyle == 0)
                            {
                                DrawTopskill(Draw, handId, object.Id[i], object.visual[i], object.opop, object.Hp[i],
                                             object.Space3, object.Space2, object.Space1, object.Skill, object.TB4,
                                             object.Space1Times, object.Space2Times, object.Space3Times);
                                object.opop++;
                            }
                            else if (config.Panelstyle == 1)
                            {
                                DrawTopskill2(Draw, handId, object.Id[i], object.visual[i], object.opop2, object.Hp[i],
                                              object.Space3, object.Space4, object.Space2, object.Space1, object.Skill, object.TB4,
                                              object.Space1Times, object.Space2Times, object.Space3Times, object.Space4Times);
                                object.opop2++;
                            }
                        }

                        if (config.Skill)
                        {
                            if (config.SkillStyle == 1)
                            {
                                DrawskillIcon(Draw,
                                              object.Id[i],
                                              object.Space4,
                                              object.Space3,
                                              object.Space2,
                                              object.Space1,
                                              object.Skill,
                                              object.TB4,
                                              object.visual[i],
                                              TXdx,
                                              (ImTextureID)nullptr,
                                              (ImTextureID)nullptr,
                                              (ImTextureID)nullptr);
                            }
                            else
                            {
                                Drawskill(Draw, object.Id[i], object.Space4, object.Space3, object.Space2, object.Space1,
                                          object.Skill, object.TB4, object.visual[i], TXdx);
                            }
                        }
                    }

                    if (Aim.Start && Aim.select_mode == 6)
                    {
                        HandleRadialTouchSelection();
                    }

                    static int lastSelectMode = -1;
                    if (lastSelectMode != Aim.select_mode)
                    {

                        if (lastSelectMode == 5)
                        {

                            selectedAvatarIndex = -1;
                            isAvatarSelectMode = false;
                        }
                        else if (lastSelectMode == 6)
                        {

                            selectedRadialIndex = -1;
                        }
                        else if (Aim.select_mode == 5)
                        {

                            isAvatarSelectMode = true;
                            selectedAvatarIndex = -1;
                        }
                        else if (Aim.select_mode == 6)
                        {

                            selectedRadialIndex = -1;
                        }
                        lastSelectMode = Aim.select_mode;
                    }

                    if (Aim.Start && isAimDown)
                    {

                        if (isXiShiSkill1Active()) {
                            continue;
                        }

                        if (config.distance[i] < Aim.distance && object.Hp[i] > 0)
                        {

                            if (!Aim.vision)
                            {
                                object.visual[i] = -1;
                            }

                            Vector2 EnemyCoord = {Hero_coord.X, Hero_coord.Y};
                            Vector2 MyCoord = {Self_coord.X, Self_coord.Y};
                            Vector2 P1 = EnemyCoord - MyCoord;
                            Vector2 P2 = CurrentPos - FirstPos;

                            float AngleP1 = atan2(P1.y, P1.x) * 180.0 / M_PI;
                            float AngleP2 = atan2(P2.y, P2.x) * 180.0 / M_PI;

                            const float threshold = 30.0f;
                            const float angleThreshold = 10.0f;

                            if (fabs(P2.x) > threshold && fabs(P2.y) > threshold &&
                                10.0f < fabs(AngleP1) && fabs(AngleP1) < 170.0f)
                            {

                                if (P2.x > 0)
                                    AngleP2 += (P2.y < 0) ? angleThreshold : -angleThreshold;
                                else
                                    AngleP2 += (P2.y < 0) ? -angleThreshold : angleThreshold;
                            }

                            acuteAngle[i] = isAimDown ? acuteAngle[i] = calculateAngleDifference(AngleP1, AngleP2) : 0;

                            switch (Aim.select_mode)
                            {
                            case 1:
                                if (small_hp <= 0 || small_hp >= object.Hp[i])
                                {
                                    small_hp = object.Hp[i];
                                    mindex = i;
                                }
                                break;

                            case 2:
                                if (small_dist <= 0 || small_dist >= config.distance[i])
                                {
                                    small_dist = config.distance[i];
                                    mindex = i;
                                }
                                break;

                            case 3:
                                if (acuteAngle[i] < minAngle && object.Hp[i] > 0 && acuteAngle[i] < Aim.angle)
                                {
                                    minAngle = acuteAngle[i];
                                    mindex = i;
                                }
                                break;

                            case 4:
                                if (object.Hp[i] > 0)
                                {
                                    Vector2 selfPos = {Self_coord.X, Self_coord.Y};
                                    Vector2 enemyPos = {Hero_coord.X, Hero_coord.Y};
                                    float minAngle = 0.0f;
                                    bool forceAll = !Aim.aimAutoDetect && isAimDown;

                                    if (calculateMinSkillAngle(selfPos, enemyPos, VectorLineStart, minAngle, forceAll))
                                    {
                                        if (minAngle < small_screen_dist)
                                        {
                                            small_screen_dist = minAngle;
                                            mindex = i;
                                        }
                                    }
                                }
                                break;

                            case 5:

                                if (selectedAvatarIndex >= 0 && selectedAvatarIndex < BYTE16)
                                {
                                    mindex = selectedAvatarIndex;
                                }
                                else
                                {

                                    if (small_dist <= 0 || small_dist >= config.distance[i])
                                    {
                                        small_dist = config.distance[i];
                                        mindex = i;
                                    }
                                }
                                break;

                            case 6:

                                if (selectedRadialIndex >= 0 && selectedRadialIndex < BYTE16)
                                {
                                    mindex = selectedRadialIndex;
                                }
                                else
                                {

                                    if (small_dist <= 0 || small_dist >= config.distance[i])
                                    {
                                        small_dist = config.distance[i];
                                        mindex = i;
                                    }
                                }
                                break;
                            }
                        }
                    }

                    if (config.behead && object.SelfSkillId == 80108 && object.SelfHp > 0 && object.Hp[i] > 0 && object.Id[i] != 225)
                    {
                        if (config.distance[i] < config.Killdistance)
                        {

                            const float killThreshold = (object.MaxHp - object.Hp[i]) * (config.KillBloodRatio / 100.0f);

                            if (object.Hp[i] < killThreshold && object.SelfSkill == 0)
                            {

                                const int touchX = displayInfo.orientation == 1 ? Touchobj.beheadX : abs_ScreenX - Touchobj.beheadX;
                                const int touchY = displayInfo.orientation == 1 ? abs_ScreenY - Touchobj.beheadY : Touchobj.beheadY;

                                Touch::Down(touchY, touchX);
                                usleep(500);
                                Touch::Up();
                            }
                        }
                        if (config.behPos)
                            DrawTouchPos(Touchobj.beheadX, Touchobj.beheadY);
                    }

                    if (config.yaoShieldBreak)
                    {
                        if (config.yaoShieldBreakPos)
                        {
                            DrawTouchPos(config.yaoShieldBreakX, config.yaoShieldBreakY);
                        }

                        int shieldValue = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray + 0x158) + 0x60)+0x1E0)+0x28)+0x60)+0x10);

                        if (shieldValue > 0 && shieldValue < config.yaoShieldBreakThreshold)
                        {

                            const int touchX = displayInfo.orientation == 1 ? config.yaoShieldBreakX : abs_ScreenX - config.yaoShieldBreakX;
                            const int touchY = displayInfo.orientation == 1 ? abs_ScreenY - config.yaoShieldBreakY : config.yaoShieldBreakY;

                            Touch::Down(touchY, touchX);
                            usleep(5000);
                            Touch::Up();
                        }
                    }

                    if (config.purification)
                    {
                        if (config.purificationpos)
                        {
                            DrawTouchPos(Touchobj.purificationX, Touchobj.purificationY);
                            if (object.SelfId == 129)
                            {
                                DrawTouchPos(Touchobj.典韦解控三技能X, Touchobj.典韦解控三技能Y);
                                DrawTouchPos(Touchobj.典韦解控一技能X, Touchobj.典韦解控一技能Y);
                            }
                        }

                        const bool shouldPurify = (object.ownstate !=0 ) &&
                                                  (config.distance[i] < config.purdistance);

                        if (shouldPurify)
                        {

                            bool canUsePurification = false;
                            bool canUsePurification2 = false;
                            bool canUsePurification3 = false;

                            if (object.SelfId == 133 && object.SelfSpace2 == 0)
                            {
                                canUsePurification = true;
                            }
                            else if (object.SelfId == 129 && object.SelfSpace2 == 0)
                            {
                                canUsePurification = true;
                            }
                            else if (object.SelfId == 129 && object.SelfSpace1 == 0 && !canUsePurification)
                            {
                                canUsePurification2 = true;
                            }
                            else if (object.SelfId == 129 && object.SelfSpace3 == 0 && !canUsePurification2)
                            {
                                canUsePurification3 = true;
                            }
                            else if (object.SelfSkill == 0 && object.SelfId != 133 && object.SelfId != 129)
                            {
                                canUsePurification = true;
                            }

                            if (canUsePurification)
                            {

                                const int touchX = displayInfo.orientation == 1 ? Touchobj.purificationX : abs_ScreenX - Touchobj.purificationX;
                                const int touchY = displayInfo.orientation == 1 ? abs_ScreenY - Touchobj.purificationY : Touchobj.purificationY;
                                Touch::Down(touchY, touchX);
                                usleep(5000);
                                Touch::Up();
                                usleep(250000);
                            }
                            if (canUsePurification2)
                            {
                                const int touchX = displayInfo.orientation == 1 ? Touchobj.典韦解控一技能X : abs_ScreenX - Touchobj.典韦解控一技能X;
                                const int touchY = displayInfo.orientation == 1 ? abs_ScreenY - Touchobj.典韦解控一技能Y : Touchobj.典韦解控一技能Y;
                                Touch::Down(touchY, touchX);
                                usleep(5000);
                                Touch::Up();
                                usleep(250000);
                            }
                            if (canUsePurification3)
                            {
                                const int touchX = displayInfo.orientation == 1 ? Touchobj.典韦解控三技能X : abs_ScreenX - Touchobj.典韦解控三技能X;
                                const int touchY = displayInfo.orientation == 1 ? abs_ScreenY - Touchobj.典韦解控三技能Y : Touchobj.典韦解控三技能Y;
                                Touch::Down(touchY, touchX);
                                usleep(5000);
                                Touch::Up();
                                usleep(250000);
                            }
                        }
                    }

                    if (config.Flypos && config.fly)
                    {
                        DrawTouchPos(Touchobj.flyX, Touchobj.flyY);
                        DrawTouchAimPos(Fly.X, Fly.Y, Fly.size);
                        DrawTouchPos(Touchobj.Space2X, Touchobj.Space2Y);
                    }

                    if (config.fly && Touch::FlyTouchpoint())
                    {
                        const bool canTriggerFly = (Flyingobj.state == 10000 || Flyingobj.stateN == 10000) &&
                                                   Flyingobj.frequency != 0 &&
                                                   !touchbuffer;

                        if (canTriggerFly)
                        {
                            touchbuffer = true;
                            thread FLY([&]()
                                       {
            if (!config.fly) {
                touchbuffer = false;
                return;
            }

            const int flyX = displayInfo.orientation == 1 ? Touchobj.flyX : abs_ScreenX - Touchobj.flyX;
            const int flyY = displayInfo.orientation == 1 ? abs_ScreenY - Touchobj.flyY : Touchobj.flyY;

            Touch::Down(flyY, flyX);
            usleep(11000);
            Touch::Up();

            if (object.Space2 == 0) {
                const int space2X = displayInfo.orientation == 1 ? Touchobj.Space2X : abs_ScreenX - Touchobj.Space2X;
                const int space2Y = displayInfo.orientation == 1 ? abs_ScreenY - Touchobj.Space2Y : Touchobj.Space2Y;

                Touch::Down(space2Y, space2X);
                usleep(11000);
                Touch::Up();
            }

            usleep(22000 * config.FlyDelay);
            touchbuffer = false; });
                            FLY.detach();
                        }
                    }

                    if (config.cardCDpos && config.cardCD)
                    {
                        DrawTouchAimPos(CardCD.X, CardCD.Y, CardCD.size);
                    }

                    if (config.cardCD)
                    {
                        auto cardCDResult = Touch::CardCDTouchpoint();

                        if (cardCDResult.triggered && !CardCD.isTapping)
                        {

                            if (cardCDResult.duration < config.cardCDTrigDelay && !touchbuffer)
                            {
                                touchbuffer = true;

                                thread CardCDThread([&, cardCDResult]()
                                                    {
                if (!config.cardCD) {
                    touchbuffer = false;
                    return;
                }

                CardCD.isTapping = true;

                for (int i = 0; i < config.cardCDRepeatCount; i++) {

                    float startX = cardCDResult.startPos.x;
                    float startY = cardCDResult.startPos.y;
                    float endX = cardCDResult.endPos.x;
                    float endY = cardCDResult.endPos.y;

                    usleep(3000);

                    const int steps = 12;
                    for (int step = 1; step < steps; step++) {
                        float t = static_cast<float>(step) / steps;
                        float x = startX + (endX - startX) * t;
                        float y = startY + (endY - startY) * t;

                        if (displayInfo.orientation == 1) {
                            Touch::Move(abs_ScreenY - y, x);
                        } else {
                            Touch::Move(y, abs_ScreenX - x);
                        }
                        usleep(1000);
                    }

                    if (displayInfo.orientation == 1) {
                        Touch::Move(abs_ScreenY - endY, endX);
                    } else {
                        Touch::Move(endY, abs_ScreenX - endX);
                    }
                    usleep(2000);
                    Touch::Up();
                    usleep(5000);
                }

                CardCD.isTapping = false;
                touchbuffer = false; });

                                CardCDThread.detach();
                            }
                        }
                    }

                    if (config.shared)
                    {
                        if (object.Hp[i] > 0)
                        {
                            character += std::to_string(object.Id[i]) + "," + std::to_string(object.Hp[i]) + "," + std::to_string(object.MaxHp) + "," + std::to_string(object.Space3) + "," + std::to_string(object.Skill) + "," + std::to_string(((int)MapPos.coord.MapX)) + "," + std::to_string(((int)MapPos.coord.MapY)) + "," + std::to_string((int)Percentblood) + "," + std::to_string(object.camp[i])
                                         + "," + std::to_string(MyComp)
                                         + "," + std::to_string(object.castle) + "," + std::to_string(object.TB4) + "==";
                        }
                    }

                    CheckBirdDrawUnlock(object.Id[i], object.camp[i], object.Space3);
                }

            }

            const std::unordered_map<int, std::pair<float, float>> HeroConfig = {
                {196, {25000.0f, 16556.25f}},
                {175, {12000.0f, 15714.429f}},
                {157, {11000.0f, 15714.429f}},
                {108, {13665.0f, 15183.339f}},
                {142, {10075.0f, 11715.0f}},
                {133, {10000.0f, 12500.0f}},
                {174, {15113.0f, 16792.0f}},
                {195, {8696.0f, 12422.0f}}
            };

                const int aimIndex = mindex;
                if (aimIndex >= 0 && aimIndex < BYTE16 &&
                    config.distance[aimIndex] < Aim.distance && (Aim.mode == 0 && Aim.select_mode == 3 ? (acuteAngle[aimIndex] < Aim.angle && acuteAngle[aimIndex] > 0) : true) && object.SelfHp > 0 && object.Hp[aimIndex] > 0 && config.distance[aimIndex] > 0 && aimIndex > -1)
                {

                    const int visibilityCheck = Aim.vision ? 257 : -1;
                    const bool isVisible = object.visual[aimIndex] == visibilityCheck ? true : false;

                    if ((Aim.vision ? isVisible : true) && (Aim.trigger ? Touch::Touchpoint() : true))
                    {
                        Target = aimIndex;

                        {
                            coord.SelfX = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray + 0x268) + 0x10) + 0x0) + 0x60));
                            coord.SelfY = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(object.selfarray + 0x268) + 0x10) + 0x0) + 0x60) + 0x8);
                        }

                        float currentDistance = 10000.0f;
                        float V_bullet = Aim.Bulletspeed;
                        if (Aim.Enable == 1)
                        {
                            auto it = HeroConfig.find(object.SelfId);
                            if (it != HeroConfig.end())
                            {
                                currentDistance = it->second.first;
                                V_bullet = it->second.second;
                                Aim.distance = currentDistance;
                            }
                        }

                        auto dist = q2djlHighPrecision(Vector2{coord.SelfX, coord.SelfY}, Vector2{Coord[aimIndex].X, Coord[aimIndex].Y});

                        float time = dist / V_bullet;

                        Vector2 targetVelocity = getXyPos(object.Heroaddr[aimIndex],object.Id[aimIndex]);

                        bool isFrequentlyChanging = config.防摆头 ? isTargetFrequentlyChangingDirection(aimIndex, targetVelocity) : false;

                        float angleRadians;
                        angleRadians = atan2(targetVelocity.y, targetVelocity.x);

                        Vector2 predictedOffset;
                        float targetSpeed = Aim.移速干预 ? object.speed[aimIndex] : 4000.0f;

                        float predictionMultiplier = Aim.Predictionsed * 0.25f;
                        Vector2 fullPredictedOffset;
                        fullPredictedOffset.x = cos(angleRadians) * targetSpeed * time * predictionMultiplier;
                        fullPredictedOffset.y = sin(angleRadians) * targetSpeed * time * predictionMultiplier;

                        Vector2 antiShakeOffset = fullPredictedOffset;
                        if (config.防摆头) {

                            float targetScaleRatio = isFrequentlyChanging ?
                                (1.0f - config.摆头预判缩减比例 / 100.0f) : 1.0f;

                            static float currentAntiShakeScale[BYTE16] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
                                                                          1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};

                            if (isFrequentlyChanging && config.摆头预判缩减比例 >= 99.0f) {

                                currentAntiShakeScale[aimIndex] = 0.0f;
                            } else {

                                float scaleSpeed = Aim.Smoothness * 0.3f;
                                currentAntiShakeScale[aimIndex] += (targetScaleRatio - currentAntiShakeScale[aimIndex]) * scaleSpeed;
                            }

                            antiShakeOffset.x = fullPredictedOffset.x * currentAntiShakeScale[aimIndex];
                            antiShakeOffset.y = fullPredictedOffset.y * currentAntiShakeScale[aimIndex];
                        }

                        Vector2 finalPredictedOffset = antiShakeOffset;
                        if (config.防摆头 && config.渐变预判) {

                            bool currentMovingState = (object.Id[aimIndex] == 548 ? object.state[aimIndex] == 1 :
                                object.state[aimIndex] == 65536 || object.Displacement[aimIndex] == 1);

                            Vector2 currentDirection = {targetVelocity.x, targetVelocity.y};

                            float directionChange = calculateDirectionAngleDifference(currentDirection, previousDirection[aimIndex]);

                            if ((currentMovingState && !previousMovingState[aimIndex]) ||
                                (currentMovingState && directionChange > config.朝向变化阈值)) {
                                currentPredictionPos[aimIndex] = {0.0f, 0.0f};
                            }

                            if (currentMovingState) {

                                targetPredictionPos[aimIndex] = antiShakeOffset;

                                Vector2 positionDiff = {
                                    targetPredictionPos[aimIndex].x - currentPredictionPos[aimIndex].x,
                                    targetPredictionPos[aimIndex].y - currentPredictionPos[aimIndex].y
                                };

                                float moveSpeed = config.渐变预判速度;
                                currentPredictionPos[aimIndex].x += positionDiff.x * moveSpeed;
                                currentPredictionPos[aimIndex].y += positionDiff.y * moveSpeed;

                                if (moveSpeed > 0.0f) {

                                    float newDiffX = targetPredictionPos[aimIndex].x - currentPredictionPos[aimIndex].x;
                                    float newDiffY = targetPredictionPos[aimIndex].y - currentPredictionPos[aimIndex].y;

                                    if ((positionDiff.x * newDiffX < 0) || (positionDiff.y * newDiffY < 0)) {
                                        currentPredictionPos[aimIndex] = targetPredictionPos[aimIndex];
                                    }
                                }

                                finalPredictedOffset = currentPredictionPos[aimIndex];

                            } else {

                                currentPredictionPos[aimIndex] = {0.0f, 0.0f};
                                targetPredictionPos[aimIndex] = {0.0f, 0.0f};
                                finalPredictedOffset = {0.0f, 0.0f};
                            }

                            previousMovingState[aimIndex] = currentMovingState;
                            if (currentMovingState) {
                                previousDirection[aimIndex] = currentDirection;
                            }
                        }

                        predictedOffset = finalPredictedOffset;

                        float smoothFactor = Aim.Smoothness;
                        Predictions[aimIndex].x = Predictions[aimIndex].x * (1 - smoothFactor) + predictedOffset.x * smoothFactor;
                        Predictions[aimIndex].y = Predictions[aimIndex].y * (1 - smoothFactor) + predictedOffset.y * smoothFactor;
                        if (aimIndex == aimIndex)
                        {

                            if (object.Id[aimIndex] == 548 ? object.state[aimIndex] == 1 : object.state[aimIndex] == 65536 || object.Displacement[aimIndex] == 1)
                            {
                                Coord[aimIndex].X += Predictions[aimIndex].x;
                                Coord[aimIndex].Y += Predictions[aimIndex].y;
                                AimCoorde.X = Coord[aimIndex].X;
                                AimCoorde.Y = Coord[aimIndex].Y;
                                Aimcoor(AimCoorde);

                                ImGui::GetForegroundDrawList()->AddCircleFilled(
                                    {AIM_coord.X, AIM_coord.Y},
                                    TXdx * 0.6f,
                                    ImGui::ColorConvertFloat4ToU32(config.color12),
                                    0
                                );
                            }
                            else
                            {
                                Coord[aimIndex].X = Coord[aimIndex].X;
                                Coord[aimIndex].Y = Coord[aimIndex].Y;
                            }

                            const float x = Coord[aimIndex].X - coord.SelfX;
                            const float y = Coord[aimIndex].Y - coord.SelfY;
                            float c = std::hypot(x, y);
                            if (c > 0)
                            {
                                Angle.x = x / c * localplayerCamp;
                                Angle.y = y / c * localplayerCamp;

                                Vector2 touchDistance = CurrentPos - FirstPos;
                                float rawDistance = std::sqrt(touchDistance.x * touchDistance.x + touchDistance.y * touchDistance.y);

                                static float lastStableDistance = 250.0f;
                                static float smoothedDistance = 250.0f;
                                static int lastAimMindex = -1;
                                const float distanceSmoothing = 0.85f;
                                const float minChangeThreshold = 15.0f;

                                if (aimIndex != lastAimMindex) {
                                    if (aimIndex >= 0 && aimIndex < BYTE16) {

                                        Predictions[aimIndex].zero();
                                        resetTargetPrediction(aimIndex);
                                    }
                                    lastStableDistance = 250.0f;
                                    smoothedDistance = 250.0f;
                                    lastAimMindex = aimIndex;
                                }

                                if (fabs(rawDistance - lastStableDistance) > minChangeThreshold)
                                {

                                    smoothedDistance = smoothedDistance * distanceSmoothing + rawDistance * (1.0f - distanceSmoothing);
                                    lastStableDistance = smoothedDistance;
                                }
                                else
                                {

                                    smoothedDistance = lastStableDistance;
                                }

                                float actualDistance = smoothedDistance;

                                float useDistance;
                                if (Aim.mode == 0 || object.SelfId == 523)
                                {
                                    useDistance = (actualDistance > 0) ? actualDistance : 250.0f;
                                }
                                else
                                {
                                    useDistance = 250.0f;
                                }
                                if (downPos.NotHaveZero())
                                {
                                    upLoadPos = downPos + Vector2(Angle.y, Angle.x) * useDistance;
                                    upLoadPosN = upLoadPos * Touch::GetScale();
                                    upLoadPosN = Touch::Touch2Screen(upLoadPosN);

                                    if (lastTouchObj)
                                    {
                                        if (Aim.mode == 0 && lastUpLoadPos != upLoadPos)
                                        {
                                            lastUpLoadPos = upLoadPos;
                                            Touch::Move(lastTouchObj, upLoadPos.x, upLoadPos.y);
                                        }
                                    }
                                }
                            }
                        }
                    }
                    else
                    {
                        upLoadPos.zero();
                    }
                }
                else
                {
                    upLoadPos.zero();

                    if (aimIndex >= 0 && aimIndex < 16) {
                        resetTargetPrediction(aimIndex);
                    }
                }

            }

    if(config.Creeps)
            {
                Wildobject.Array = 驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(Core_bss + 0x2538) + 0x3B8) + 0x88) + 0x140);
                Wildobject.XJArray = 驱动->读取指针(驱动->读取指针(Core_bss + 0x17efb8) + 0x2F8); // S45正式服: 兵线地址 0x17efb8 → 兵线二层 0x2F8
                Wildobject.FxwArray = 驱动->读取指针(驱动->读取指针(驱动->读取指针(Core_bss + 0x2538) + 0x388) + 0xE90);

                for (int i = 0; i < 50; ++i) // S45正式服: 兵线数组 50 槽 (参考 number=50)
                {
                    Wildobject.YGArray = 驱动->读取指针(Wildobject.Array + i * 0x18);
                    Wildobject.XjArray = 驱动->读取指针(Wildobject.XJArray + i * 0x18);

                    Wildobject.FxwArray2 = 驱动->读取指针(Wildobject.FxwArray + i * 0x18);

                    Wildobject.WildId = 驱动->读取整数(Wildobject.YGArray + 0xC0);
                    Wildobject.XJId = 驱动->读取整数(Wildobject.XjArray + 0x50);
                    Wildobject.XJCamp = 驱动->读取整数(Wildobject.XjArray + 0x5C); // S44: camp 0x58->0x5C (与英雄/野怪/小兵一致)

                    // S44 ★ 小兵血量/坐标(QY readMinionHp + bx+0x250→+0x60 坐标链)
                    long _xjHpBase = Wildobject.XjArray ? 驱动->读取指针(Wildobject.XjArray + 0x188) : 0;
                    int _xjHp = _xjHpBase ? 驱动->读取整数(_xjHpBase + 0xC0) : 0;
                    long _xjCoordMid = Wildobject.XjArray ? 驱动->读取指针(Wildobject.XjArray + 0x250) : 0;
                    long _xjCoordNode = _xjCoordMid ? 驱动->读取指针(驱动->读取指针(_xjCoordMid + 0xF0) + 0x60) : 0; // S45正式服: +0xF0 层后 +0x60
                    int _xjX = _xjCoordNode ? 驱动->读取整数(_xjCoordNode) : 0;
                    int _xjY = _xjCoordNode ? 驱动->读取整数(_xjCoordNode + 0x8) : 0;

                    // S44 ★ 兵线绘制 (与英雄同款 mapScale 公式, 走 DrawBingxianClamped → 小地图框内)
                    if (config.Bing &&
                        Wildobject.XJCamp == foeComp &&
                        _xjHp > 0 &&
                        (_xjX != 0 || _xjY != 0)) // S45正式服: 参考兵线循环无id过滤(仅阵营+血量+坐标)
                    {
                        const float mapScale_Bing = rientation * Wwra / 50000.0f;
                        float armMapX = _xjX * mapScale_Bing + Wwra + mapAbouto + (config.Txabout * 100);
                        float armMapY = _xjY * mapScale_Bing * -1 + Wwra + mapUp + (config.Txupdown * 100);
                        DrawBingxianClamped(Draw, armMapX, armMapY);
                    }

                    // S45 兵线实体: 屏幕实体圈 (TroopEntity==0 开启, 参考 所有功能偏移.hpp 实体兵线: CalMatrixMem 后画圈)
                    if (config.TroopEntity == 0 &&
                        Wildobject.XJCamp == foeComp &&
                        _xjHp > 0 &&
                        (_xjX != 0 || _xjY != 0))
                    {
                        struct Coord _armCoord = {(float)_xjX, (float)_xjY};
                        ArmCoor(_armCoord);
                        DrawBingxianentity(Draw);
                    }

                    Wildobject.FxwId = 驱动->读取整数(Wildobject.FxwArray2 + 0x60);
                    Wildobject.FxwCamp = 驱动->读取整数(Wildobject.FxwArray2 + 0x5c);

                    if (i < MAX_MONSTERS && monsterTimerCD[i] > 0) {
                        // S45: 优先用游戏记录自带计时 (记录+0x240=cd, +0x1E4=maxcd, ms/1000)
                        int _recCd0 = Wildobject.YGArray ? 驱动->读取整数(Wildobject.YGArray + 0x240) / 1000 : 0;
                        int _recMaxcd0 = Wildobject.YGArray ? 驱动->读取整数(Wildobject.YGArray + 0x1E4) / 1000 : 0;
                        Wildobject.Hp = 0;
                        Wildobject.MaxHp = 0;
                        if (_recMaxcd0 > 0) {
                            Wildobject.Cd = _recCd0;
                            Wildobject.Maxcd = _recMaxcd0;
                        } else {
                            int cachedId = monsterCacheID[i] > 0 ? monsterCacheID[i] : Wildobject.WildId;
                            updateMonsterTimer(i, 0, cachedId);
                            Wildobject.Cd = monsterTimerCD[i];
                            Wildobject.Maxcd = getMonsterRespawnTime(cachedId);
                        }

                        if (monsterCacheMapX[i] != 0 || monsterCacheMapY[i] != 0) {
                            WildPos.coord.MapX = monsterCacheMapX[i];
                            WildPos.coord.MapY = monsterCacheMapY[i];
                            if (config.Creeps) {
                                DrawWlidClamped(Draw, 0, 0, Wildobject.Cd, Wildobject.Maxcd, WildPos.coord.MapX, WildPos.coord.MapY, TXdx);
                            }
                        }
                        continue;
                    }

                    long hpPtr = 驱动->读取指针(驱动->读取指针(Wildobject.YGArray + 0x3A0) + 0x188);
                    long _dragonActor = 0;

                    if (Wildobject.WildId == 1660221)
                    {
                        hpPtr = 驱动->读取指针(驱动->读取指针(驱动->读取指针(Wildobject.YGArray + 0x10) +0x38)+ 0x188);
                        if(hpPtr == 0)
                        {
                            hpPtr = 驱动->读取指针(驱动->读取指针(Wildobject.YGArray -0xF0) +0x188);
                        }
                        if (hpPtr == 0)
                        {
                            // S45: 老链失效走参考文件 actor 数组链 (兵线地址+0x3B8 → 槽 → actor+0x50==1660221)
                            long _aroot = 驱动->读取指针(Core_bss + 0x17efb8);
                            long _aarr = _aroot ? 驱动->读取指针(_aroot + 0x3B8) : 0;
                            if (_aarr) {
                                for (int a = 0; a < 256; ++a) {
                                    long _actor = 驱动->读取指针(_aarr + a * 0x18);
                                    if (_actor && 驱动->读取整数(_actor + 0x50) == 1660221) {
                                        _dragonActor = _actor;
                                        break;
                                    }
                                }
                            }
                            if (_dragonActor) {
                                hpPtr = 驱动->读取指针(_dragonActor + 0x188);
                            }
                        }
                    }
                    Wildobject.Hp = hpPtr ? 驱动->读取整数(hpPtr + 0xC0) : 0; // S44: 0xA8->0xC0 野怪血量
                    Wildobject.MaxHp = hpPtr ? 驱动->读取整数(hpPtr + 0xC8) : 0; // S44: 0xB0->0xC8 野怪最大血量

                    if (Wildobject.WildId == 1660221)
                    {
                        WildPos.coord.X = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(Wildobject.YGArray + 0x10) +0x38)+ 0x250) + 0x78));
                        WildPos.coord.Y = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(Wildobject.YGArray + 0x10) +0x38)+ 0x250) + 0x78) + 0x8);
                        if(WildPos.coord.X == 0)
                        {
                            WildPos.coord.X = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(Wildobject.YGArray - 0xF0)+ 0x250) + 0x78));
                            WildPos.coord.Y = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(Wildobject.YGArray - 0xF0) + 0x250) + 0x78) + 0x8);
                        }
                        if (WildPos.coord.X == 0 && _dragonActor)
                        {
                            // S45: 参考文件 actor 链: actor+0x250 → +0x78 → +0x0/+0x8
                            long _dTr = 驱动->读取指针(_dragonActor + 0x250);
                            long _dPos = _dTr ? 驱动->读取指针(_dTr + 0x78) : 0;
                            WildPos.coord.X = _dPos ? 驱动->读取整数(_dPos) : 0;
                            WildPos.coord.Y = _dPos ? 驱动->读取整数(_dPos + 0x8) : 0;
                        }
                    }
                    else
                    {
                        WildPos.coord.X = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(Wildobject.YGArray + 0x3A0) + 0x250) + 0x78));
                        WildPos.coord.Y = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(Wildobject.YGArray + 0x3A0) + 0x250) + 0x78) + 0x8);
                    }

                    FxwPos.coord.X = 驱动->读取整数(驱动->读取指针(驱动->读取指针(Wildobject.FxwArray2 + 0x250) + 0x60));
                    FxwPos.coord.Y = 驱动->读取整数(驱动->读取指针(驱动->读取指针(Wildobject.FxwArray2 + 0x250) + 0x60) + 0x8);

                    // S45: 复活计时直接读游戏记录 (参考: 记录+0x240=cd, +0x1E4=maxcd, ms/1000)
                    int _recCd = Wildobject.YGArray ? 驱动->读取整数(Wildobject.YGArray + 0x240) / 1000 : 0;
                    int _recMaxcd = Wildobject.YGArray ? 驱动->读取整数(Wildobject.YGArray + 0x1E4) / 1000 : 0;
                    if (_recMaxcd > 0) {
                        Wildobject.Maxcd = _recMaxcd;
                        Wildobject.Cd = _recCd;
                    } else if (i < MAX_MONSTERS) {
                        updateMonsterTimer(i, Wildobject.Hp, Wildobject.WildId);
                        int respawnTime = getMonsterRespawnTime(Wildobject.WildId);
                        if (respawnTime > 0) {
                            if (monsterTimerCD[i] > 0) {
                                Wildobject.Maxcd = respawnTime;
                                Wildobject.Cd = monsterTimerCD[i];
                                Wildobject.Hp = 0;
                                Wildobject.MaxHp = 0;
                            } else if (Wildobject.Hp > 0) {
                                Wildobject.Maxcd = respawnTime;
                                Wildobject.Cd = respawnTime;
                            } else {
                                Wildobject.Cd = 0;
                                Wildobject.Maxcd = 0;
                            }
                        } else {
                            Wildobject.Cd = 0;
                            Wildobject.Maxcd = 0;
                        }
                    } else {
                        Wildobject.Cd = 0;
                        Wildobject.Maxcd = 0;
                    }

                    if (i < 24)
                    {
                        WildPos.coord = smoothPosition(i, WildPos.coord.X, WildPos.coord.Y, YprevPosX, YprevPosY);
                    }

                    WildCoor(WildPos.coord);
                    TrapCoor(TrapPos.coord);

                    const float mapScale = rientation * Wwra / (50000.0f - config.WildScale * 1000.0f + resolutionMapOffset);
                    WildPos.coord.MapX = 驱动->读取整数(Wildobject.YGArray + 0x2B8) * mapScale + Wwra + mapAbouto + (config.Txabout * 100);
                    WildPos.coord.MapY = 驱动->读取整数(Wildobject.YGArray + 0x2C0) * mapScale * -1 + Wwra + mapUp + (config.Txupdown * 100);
                    FxwPos.coord.MapX = FxwPos.coord.X * mapScale + Wwra + mapAbouto + (config.Txabout * 100) - 100;
                    FxwPos.coord.MapY = FxwPos.coord.Y * mapScale * -1 + Wwra + mapUp + (config.Txupdown * 100);

                    if (i < MAX_MONSTERS && Wildobject.Hp > 0) {
                        monsterCacheMapX[i] = WildPos.coord.MapX;
                        monsterCacheMapY[i] = WildPos.coord.MapY;
                    }

                    if (config.Creeps)
                    {
                        DrawWlidClamped(Draw, Wildobject.Hp, Wildobject.MaxHp, Wildobject.Cd, Wildobject.Maxcd, WildPos.coord.MapX, WildPos.coord.MapY, TXdx);
                    }
                    if (config.Creeps && Wildobject.XJCamp == foeComp)
                    {
                        DrawTrap(Draw, Wildobject.XJId);
                    }

                    if (Wildobject.FxwNumber > 1 && config.DrawBird)
                    {

                        DrawFxw(Draw, FxwPos.coord.MapX, FxwPos.coord.MapY, Wildobject.FxwId, Wildobject.FxwCamp, Wildobject.FxwNumber);
                    }

                    bool canPunish = config.Wildiscipline &&
                                     object.SelfSkill == 0 &&
                                     (object.SelfSkillId == 80116 || object.SelfSkillId == 80104);

#if ENABLE_AUTO_SMITE_LOG
                    {
                        static unsigned s_asGateLog = 0;
                        if (config.Wildiscipline && (++s_asGateLog % 90u) == 0u && !canPunish) {
                            printf("[惩戒] gate未过: skillId=%d(需80116/80104) selfSkill=%d(需0) WildOn=%d\n",
                                   object.SelfSkillId, object.SelfSkill, config.Wildiscipline ? 1 : 0);
                        }
                    }
#endif

                    if (canPunish)
                    {

                        int disciplinary;
                        disci = 0;

                        // S45 正式服: 惩戒地址 0x1078, 链 lil2cpp+0x1078 → +0x88 → +0x30 → +0x2D8 → +0x10 → +0x244
                        disciplinary = 驱动->读取整数(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(驱动->读取指针(Cppp_bss + 0x1078) + 0x88) + 0x30) + 0x2D8) + 0x10) + 0x244);

                        disci = disciplinary;

                        bool isTargetCreep = (Wildobject.WildId == 266010 || Wildobject.WildId == 266011 ||
                                              Wildobject.WildId == 166012 || Wildobject.WildId == 166009 ||
                                              Wildobject.WildId == 166018 || Wildobject.WildId == 166022 ||
                                              Wildobject.WildId == 1660221 || Wildobject.WildId == 164101);

#if ENABLE_AUTO_SMITE_LOG
                        {
                            static unsigned s_asCreepLog = 0;
                            if ((++s_asCreepLog % 45u) == 0u) {
                                printf("[惩戒] skillId=%d selfSkill=%d disc=%d wildId=%d listOk=%d cpp_bss=%p\n",
                                       object.SelfSkillId, object.SelfSkill, disciplinary, Wildobject.WildId,
                                       isTargetCreep ? 1 : 0, (void *)(uintptr_t)Cppp_bss);
                            }
                        }
#endif

                        if (isTargetCreep)
                        {

                            Wildobject.distance[i] = WildistanceHighPrecision(WildPos.coord);

#if ENABLE_AUTO_SMITE_LOG
                            {
                                static unsigned s_asDetailLog = 0;
                                if ((++s_asDetailLog % 30u) == 0u) {
                                    const long d = Wildobject.distance[i];
                                    const int hpThr = (int)(disciplinary * 0.95);
                                    const bool distOk = (d < 7400 && d != 0);
                                    const bool hpGate = (Wildobject.Hp > 0);
                                    const bool hpPct = (Wildobject.Hp < hpThr);
                                    const bool visOk = config.WildisciplinePeople ? (object.SelfVisual == 257) : true;
                                    printf("[惩戒] i=%d hp=%d disc=%d hpThr95=%d dist=%ld distOk=%d hp>0=%d hp<thr=%d SelfVis=%d visOk=%d touchbuf=%d\n",
                                           i, Wildobject.Hp, disciplinary, hpThr, d,
                                           distOk ? 1 : 0, hpGate ? 1 : 0, hpPct ? 1 : 0,
                                           object.SelfVisual, visOk ? 1 : 0, touchbuffer ? 1 : 0);
                                }
                            }
#endif

                            if (Wildobject.distance[i] < 7400 && Wildobject.distance[i] != 0 && Wildobject.Hp > 0)
                            {

                                if (Wildobject.Hp < disciplinary * 0.95)
                                {

                                    bool shouldPunish = false;

                                    if (config.WildisciplinePeople)
                                    {

                                        shouldPunish = (object.SelfVisual == 257);
                                    }
                                    else
                                    {

                                        shouldPunish = true;
                                    }

                                    if (shouldPunish)
                                    {

                                        if (!touchbuffer)
                                        {
#if ENABLE_AUTO_SMITE_LOG
                                            printf("[惩戒] >>> 执行触摸 wildId=%d hp=%d dist=%ld disc=%d\n",
                                                   Wildobject.WildId, Wildobject.Hp, (long)Wildobject.distance[i], disciplinary);
#endif
                                            touchbuffer = true;
                                            thread cj([&]()
                                                      {
                                        if (!config.Wildiscipline) {
                                            touchbuffer = false;
                                            return;
                                        }

                                        int touchX = displayInfo.orientation == 1 ?
                                            Touchobj.PunishmentX : abs_ScreenX - Touchobj.PunishmentX;
                                        int touchY = displayInfo.orientation == 1 ?
                                            abs_ScreenY - Touchobj.PunishmentY : Touchobj.PunishmentY;

                                        Touch::Down(touchY, touchX);
                                        usleep(3000);
                                        Touch::Up();

                                        int delayTime = static_cast<int>(50000 * config.PunishmentSpeed);
                                        usleep(delayTime);

                                        touchbuffer = false; });
                                            cj.detach();
                                        }
                                    }
                                }
                            }
                        }
                    }

                    if (config.Wildisciplinepos)
                    {
                        DrawTouchPos(Touchobj.PunishmentX, Touchobj.PunishmentY);
                    }

                    if (config.shared && (Wildobject.Maxcd == 60 || Wildobject.Maxcd == 70 || Wildobject.Maxcd == 90))
                    {
                        creeps += std::to_string(3) + "," +
                                  std::to_string(Wildobject.Cd) + "," +
                                  std::to_string(70) + "," +
                                  std::to_string(WildPos.coord.MapX) + "," +
                                  std::to_string(WildPos.coord.MapY) + "==";
                    }
                }
            }

            // S45: 伴生野怪/龙王实体血量 (参考 所有功能偏移.hpp: actor数组=兵线地址+0x3B8, 仅 2660081/2660521/2660531/1660221, camp==0)
            if (config.Creeps && config.Wildentity == 0)
            {
                long _actorRoot2 = 驱动->读取指针(Core_bss + 0x17efb8);
                long _actorArr2 = _actorRoot2 ? 驱动->读取指针(_actorRoot2 + 0x3B8) : 0;
                if (_actorArr2)
                {
                    const float mapScale_act = rientation * Wwra / (50000.0f - config.WildScale * 1000.0f + resolutionMapOffset);
                    for (int a = 0; a < 256; ++a)
                    {
                        long _act = 驱动->读取指针(_actorArr2 + a * 0x18);
                        if (!_act) continue;
                        int _actId = 驱动->读取整数(_act + 0x50);
                        int _actCamp = 驱动->读取整数(_act + 0x5C);
                        if (_actCamp != 0) continue;
                        if (_actId != 2660081 && _actId != 2660521 && _actId != 2660531 && _actId != 1660221) continue;
                        long _actHpRoot = 驱动->读取指针(_act + 0x188);
                        int _actHp = _actHpRoot ? 驱动->读取整数(_actHpRoot + 0xC0) : 0;
                        if (_actHp <= 0) continue;
                        long _actTr = 驱动->读取指针(_act + 0x250);
                        long _actPos = _actTr ? 驱动->读取指针(_actTr + 0x78) : 0;
                        if (!_actPos) continue;
                        int _actX = 驱动->读取整数(_actPos);
                        int _actY = 驱动->读取整数(_actPos + 0x8);
                        if (_actX == 0 && _actY == 0) continue;
                        struct Coord _actCoord = {(float)_actX, (float)_actY};
                        WildCoor(_actCoord);
                        WildPos.coord.MapX = _actX * mapScale_act + Wwra + mapAbouto + (config.Txabout * 100);
                        WildPos.coord.MapY = _actY * mapScale_act * -1 + Wwra + mapUp + (config.Txupdown * 100);
                        DrawWlidClamped(Draw, _actHp, _actHp, 0, 0, WildPos.coord.MapX, WildPos.coord.MapY, TXdx);
                    }
                }
            }

            if (config.Movement)
            {
                ImGui::GetForegroundDrawList()->AddCircle(
                    ImVec2(MoveX, MoveY),
                    MovePos, ImColor(0, 123, 255, 255), 25,
                    4);
            }

            if (config.shared)
            {
                gameDataStr = "gameData" + 设备id + "[==][==]" + character + "---" + creeps + "---" + soldier + "---" + std::to_string(foeComp);
                char *gameData = (char *)gameDataStr.data();

                send(socket_fd, gameData, strlen(gameData), 0);
            }

        }


    DrawAimDebugInfo();

    S43Export::FrameCommit(
        (int32_t)coord.SelfX,
        (int32_t)coord.SelfY,
        (uint64_t)object.selfarray
    );

  }

void DrawAimDebugInfo()
{
    if (!config.调试信息显示) {
        return;
    }

    auto displayInfo = android::ANativeWindowCreator::GetDisplayInfo();
    int screenWidth = displayInfo.width;
    int screenHeight = displayInfo.height;

    float startX = screenWidth - 300.0f;
    float startY = 50.0f;
    float lineHeight = 25.0f;
    float currentY = startY;

    ImVec4 debugColor = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);

    ImDrawList* drawList = ImGui::GetForegroundDrawList();

    ImVec2 bgMin(startX - 10, startY - 10);
    ImVec2 bgMax(startX + 290, startY + 200);
    drawList->AddRectFilled(bgMin, bgMax, ImGui::ColorConvertFloat4ToU32(ImVec4(0.0f, 0.0f, 0.0f, 0.7f)));
    drawList->AddRect(bgMin, bgMax, ImGui::ColorConvertFloat4ToU32(debugColor), 3.0f);

    drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), "自瞄调试信息");
    currentY += lineHeight + 5;

    if (mindex >= 0 && mindex < BYTE16) {

        std::string targetInfo = "目标ID: " + std::to_string(object.Id[mindex]);
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), targetInfo.c_str());
        currentY += lineHeight;

        std::string targetPos = "目标位置: (" + std::to_string((int)Coord[mindex].X) + ", " + std::to_string((int)Coord[mindex].Y) + ")";
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), targetPos.c_str());
        currentY += lineHeight;

        std::string predictionPos = "预判位置: (" + std::to_string((int)Predictions[mindex].x) + ", " + std::to_string((int)Predictions[mindex].y) + ")";
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), predictionPos.c_str());
        currentY += lineHeight;

        Vector2 targetVelocity = getXyPos(object.Heroaddr[mindex], object.Id[mindex]);
        float angleRadians = atan2(targetVelocity.y, targetVelocity.x);
        float angleDegrees = angleRadians * 180.0f / M_PI;
        std::string directionInfo = "目标朝向: " + std::to_string((int)angleDegrees) + "°";
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), directionInfo.c_str());
        currentY += lineHeight;

        std::string speedInfo = "目标速度: " + std::to_string((int)object.speed[mindex]);
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), speedInfo.c_str());
        currentY += lineHeight;

        std::string aimStatus = "自瞄状态: " + std::string(isAimDown ? "按下" : "未按下");
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), aimStatus.c_str());
        currentY += lineHeight;

        std::string aimAngle = "瞄准角度: (" + std::to_string((int)(Angle.x * 180.0f / M_PI)) + "°, " + std::to_string((int)(Angle.y * 180.0f / M_PI)) + "°)";
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), aimAngle.c_str());
        currentY += lineHeight;

        float dist = q2djlHighPrecision(Vector2{coord.SelfX, coord.SelfY}, Vector2{Coord[mindex].X, Coord[mindex].Y});
        std::string distanceInfo = "目标距离: " + std::to_string((int)dist);
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), distanceInfo.c_str());
        currentY += lineHeight;

        bool isFrequentlyChanging = config.防摆头 ? isTargetFrequentlyChangingDirection(mindex, targetVelocity) : false;
        std::string shakeInfo = "防摆头: " + std::string(isFrequentlyChanging ? "触发" : "正常");
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), shakeInfo.c_str());
        currentY += lineHeight;

        if (config.防摆头 && config.渐变预判) {
            std::string gradientInfo = "渐变预判: (" + std::to_string((int)currentPredictionPos[mindex].x) + ", " + std::to_string((int)currentPredictionPos[mindex].y) + ")";
            drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), gradientInfo.c_str());
            currentY += lineHeight;
        }

    } else {

        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), "无有效目标");
        currentY += lineHeight;

        std::string aimStatus = "自瞄状态: " + std::string(isAimDown ? "按下" : "未按下");
        drawList->AddText(ImVec2(startX, currentY), ImGui::ColorConvertFloat4ToU32(debugColor), aimStatus.c_str());
        currentY += lineHeight;
    }

}

void DrawAvatarSelectionCircle(ImDrawList *Draw) {

}

void HandleAvatarTouchSelection() {

}

void DrawRadialSelectionWheel(ImDrawList *Draw) {

    std::vector<std::pair<int, ImTextureID>> validTargets;

    for (int i = 0; i < BYTE16 && validTargets.size() < 5; i++) {
        if (object.Hp[i] > 0 && config.distance[i] > 0 && config.distance[i] < Aim.distance) {

            if (Aim.vision) {
                const int visibilityCheck = 257;
                if (object.visual[i] != visibilityCheck) continue;
            }

            ImTextureID avatar = NULL;
            if (object.Id[i] == 225) {
                avatar = HeadPortraitVK[225].DS;
            } else if (object.Id[i] > 100 && object.Id[i] < 600) {
                avatar = 内存图片集合[object.Id[i]];
            } else {
                avatar = 内存图片集合[object.Id[i] == 621 ? 113 : 150];
            }

            validTargets.push_back(std::make_pair(i, avatar));
        }
    }

    if (!validTargets.empty()) {

        radialCircleCenterX = abs_ScreenX / 2.0f;
        radialCircleCenterY = abs_ScreenY / 2.0f;

        DrawRadialAimPos(radialCircleCenterX, radialCircleCenterY, 200.0f, validTargets, selectedRadialIndex);
    }
}

void HandleRadialTouchSelection() {

    ImGuiIO& io = ImGui::GetIO();
    Vector2 touchPos = CurrentPos;

    float centerX = radialCircleCenterX;
    float centerY = radialCircleCenterY;
    const float radialSize = 200.0f;

    float dx = touchPos.x - centerX;
    float dy = touchPos.y - centerY;
    float distance = sqrt(dx * dx + dy * dy);

    if (distance <= radialSize && distance > 30.0f && io.MouseDown[0]) {

        std::vector<int> validTargetIndices;
        for (int i = 0; i < BYTE16; i++) {
            if (object.Hp[i] > 0 && config.distance[i] > 0 && config.distance[i] < Aim.distance) {
                if (Aim.vision) {
                    const int visibilityCheck = 257;
                    if (object.visual[i] != visibilityCheck) continue;
                }
                validTargetIndices.push_back(i);
                if (validTargetIndices.size() >= 5) break;
            }
        }

        if (!validTargetIndices.empty()) {

            const int maxTargets = 5;
            const float radius = radialSize * 0.7f;
            const float avatarTouchRadius = radialSize * 0.3f;

            float minDistance = FLT_MAX;
            int closestTargetIndex = -1;

            for (size_t i = 0; i < validTargetIndices.size() && i < maxTargets; ++i) {

                float angle = (i * 2.0f * M_PI / maxTargets) - M_PI/2.0f;
                float avatarX = centerX + cos(angle) * radius;
                float avatarY = centerY + sin(angle) * radius;

                float avatarDx = touchPos.x - avatarX;
                float avatarDy = touchPos.y - avatarY;
                float avatarDistance = sqrt(avatarDx * avatarDx + avatarDy * avatarDy);

                if (avatarDistance <= avatarTouchRadius && avatarDistance < minDistance) {
                    minDistance = avatarDistance;
                    closestTargetIndex = i;
                }
            }

            if (closestTargetIndex >= 0 && closestTargetIndex < validTargetIndices.size()) {
                selectedRadialIndex = validTargetIndices[closestTargetIndex];
            }
        }
    } else {

        selectedRadialIndex = -1;
    }
}
