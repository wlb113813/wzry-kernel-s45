#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <cmath>
#include <linux/input.h>
#include <linux/uinput.h>
#include <vector>
#include <thread>
#include <unordered_map>
#include <sys/uio.h>  // 添加writev支持
#include <chrono>     // ????????
#include <atomic>
#include <algorithm>
#include <cstdint>
#include <array>
#include <cerrno>
#include <mutex>     // 添加时间控制支持
#include "spinlock.h"
#include <android/log.h>
#include "imgui.h"
#include "TouchHelperA.h"
#include "Utils.h"
#include "draw.h"
#include "../My_Utils/timer.h"
#include "../src/Android_draw/Confing.h"

// 定义分支预测宏
#ifndef likely
#define likely(x)       __builtin_expect(!!(x), 1)
#define unlikely(x)     __builtin_expect(!!(x), 0)
#endif

#define maxE 5
#define maxF 10
#define UNGRAB 0
#define GRAB 1
extern Config config; // 添加配置变量声明

// 前向声明统计结构体
struct TouchRateStats {
    double processRate;
    double avgLatency;
    int bufferedCount;
    double loadFactor;
    int droppedEvents;
};

extern int lastSlot;
extern Vector2 CurrentPos;
extern Vector2 FirstPos;
extern Vector2 downPos;
extern Vector2 upLoadPos;
extern Vector2 upLoadPosN;
extern bool isAimDown;//瞄准
extern bool Start;





namespace Touch {

    static struct {
        input_event downEvent[2]{{{}, EV_KEY, BTN_TOUCH,       1}, {{}, EV_KEY, BTN_TOOL_FINGER, 1}};
        input_event event[512]{0};
    } input;

    static Vector2 touch_scale{1.0f, 1.0f};

    static Vector2 screenSize;
    
    // 专业触控采样率控制系统
    struct TouchEvent {
        Vector2 pos;
        bool isDown;
        int id;
        std::chrono::high_resolution_clock::time_point timestamp;
        bool processed = false;
    };
    
    struct TouchRateController {
        // 令牌桶算法参数
        double tokens = 0.0;
        double maxTokens = 10.0;
        double refillRate = 1000.0; // tokens per second
        std::chrono::high_resolution_clock::time_point lastRefill;
        
        // 事件缓冲区
        static constexpr int BUFFER_SIZE = 64;
        TouchEvent eventBuffer[BUFFER_SIZE];
        int bufferHead = 0;
        int bufferTail = 0;
        int bufferedCount = 0;
        
        // 插值和预测
        Vector2 lastValidPos[10]; // 最近10个有效位置
        std::chrono::high_resolution_clock::time_point lastValidTime[10];
        int validPosIndex = 0;
        
        // 统计信息
        int totalEvents = 0;
        int processedEvents = 0;
        int droppedEvents = 0;
        double avgLatency = 0.0;
        std::chrono::high_resolution_clock::time_point statsResetTime;
        
        // 自适应参数
        double adaptiveThreshold = 0.95; // 95%处理率阈值
        double loadFactor = 1.0;
        bool adaptiveMode = true;
        
        TouchRateController() {
            auto now = std::chrono::high_resolution_clock::now();
            lastRefill = now;
            statsResetTime = now;
            
            // 初始化位置历史
            for (int i = 0; i < 10; i++) {
                lastValidPos[i] = Vector2{0, 0};
                lastValidTime[i] = now;
            }
        }
        
        // 令牌桶填充
        void refillTokens() {
            auto now = std::chrono::high_resolution_clock::now();
            auto elapsed = std::chrono::duration<double>(now - lastRefill).count();
            
            if (elapsed > 0) {
                double newTokens = elapsed * refillRate * loadFactor;
                tokens = std::min(maxTokens, tokens + newTokens);
                lastRefill = now;
            }
        }
        
        // 消费令牌
        bool consumeToken() {
            refillTokens();
            if (tokens >= 1.0) {
                tokens -= 1.0;
                return true;
            }
            return false;
        }
        
        // 插值计算
        Vector2 interpolatePosition(const Vector2& current, std::chrono::high_resolution_clock::time_point currentTime) {
            if (validPosIndex == 0) return current;
            
            // 使用最近两个有效位置进行线性插值
            int prev = (validPosIndex - 1 + 10) % 10;
            int prevPrev = (validPosIndex - 2 + 10) % 10;
            
            if (validPosIndex < 2) return current;
            
            auto timeDiff = std::chrono::duration<double>(currentTime - lastValidTime[prev]).count();
            auto prevTimeDiff = std::chrono::duration<double>(lastValidTime[prev] - lastValidTime[prevPrev]).count();
            
            if (prevTimeDiff > 0 && timeDiff > 0) {
                Vector2 velocity = (lastValidPos[prev] - lastValidPos[prevPrev]) / prevTimeDiff;
                Vector2 predicted = lastValidPos[prev] + velocity * timeDiff;
                
                // 加权平均：75%插值 + 25%原始
                return Vector2{
                    predicted.x * 0.75f + current.x * 0.25f,
                    predicted.y * 0.75f + current.y * 0.25f
                };
            }
            
            return current;
        }
        
        // 记录有效位置
        void recordValidPosition(const Vector2& pos, std::chrono::high_resolution_clock::time_point time) {
            lastValidPos[validPosIndex] = pos;
            lastValidTime[validPosIndex] = time;
            validPosIndex = (validPosIndex + 1) % 10;
        }
        
        // 添加事件到缓冲区
        bool addEvent(const TouchEvent& event) {
            if (bufferedCount >= BUFFER_SIZE) {
                droppedEvents++;
                return false;
            }
            
            eventBuffer[bufferTail] = event;
            bufferTail = (bufferTail + 1) % BUFFER_SIZE;
            bufferedCount++;
            totalEvents++;
            return true;
        }
        
        // 处理缓冲的事件
        bool processNextEvent(TouchEvent& outEvent) {
            if (bufferedCount == 0) return false;
            
            outEvent = eventBuffer[bufferHead];
            bufferHead = (bufferHead + 1) % BUFFER_SIZE;
            bufferedCount--;
            
            if (!outEvent.processed && consumeToken()) {
                outEvent.processed = true;
                processedEvents++;
                
                // 计算延迟
                auto now = std::chrono::high_resolution_clock::now();
                auto latency = std::chrono::duration<double, std::milli>(now - outEvent.timestamp).count();
                avgLatency = (avgLatency * 0.9) + (latency * 0.1); // 指数移动平均
                
                return true;
            }
            
            return false;
        }
        
        // 自适应调整
        void adaptiveAdjustment() {
            if (!adaptiveMode) return;
            
            auto now = std::chrono::high_resolution_clock::now();
            auto elapsed = std::chrono::duration<double>(now - statsResetTime).count();
            
            if (elapsed >= 1.0) { // 每秒调整一次
                double processRate = totalEvents > 0 ? (double)processedEvents / totalEvents : 1.0;
                
                if (processRate < adaptiveThreshold) {
                    // 处理率过低，降低负载因子
                    loadFactor = std::max(0.5, loadFactor * 0.95);
                } else if (processRate > 0.98) {
                    // 处理率很高，可以适当提升
                    loadFactor = std::min(1.2, loadFactor * 1.02);
                }
                
                // 重置统计
                totalEvents = processedEvents = droppedEvents = 0;
                statsResetTime = now;
            }
        }
        
        // 更新参数
        void updateRateLimit(int targetHz) {
            if (targetHz > 0) {
                refillRate = (double)targetHz;
                maxTokens = std::max(1.0, refillRate / 100.0); // 最大令牌数为目标频率的1%
            }
        }
        
        // 获取统计信息
        struct Stats {
            double processRate;
            double avgLatency;
            int bufferedCount;
            double loadFactor;
            int droppedEvents;
        };
        
        Stats getStats() const {
            Stats stats;
            stats.processRate = totalEvents > 0 ? (double)processedEvents / totalEvents : 1.0;
            stats.avgLatency = avgLatency;
            stats.bufferedCount = bufferedCount;
            stats.loadFactor = loadFactor;
            stats.droppedEvents = droppedEvents;
            return stats;
        }
    };
    
    static TouchRateController rateController;
    
    // 兼容性统计（用于UI显示）
    static int touch_event_counter = 0;
    static std::atomic<int> actual_touch_fps{0};
    static std::chrono::steady_clock::time_point fps_calc_time = std::chrono::steady_clock::now();
    
    
    
    static std::vector<Device> devices;

    static int nowfd = -1;

    static std::atomic<int> orientation{0};

    static std::atomic<bool> initialized{false};
    static std::vector<pthread_t> workerThreads;
    static std::recursive_mutex deviceStateMutex;
    static std::mutex pendingInputMutex;
    static Vector2 pendingMousePos{};
    static bool pendingMouseDown = false;
    static bool pendingMouseValid = false;
    static bool uploadFirstDown = true;

    static bool readOnly = false;

    static std::atomic<bool> otherTouch{false};

    static std::function<void(std::vector<Device> *)> callback;

    static spinlock lock;
    
    static constexpr int kMaxTouchObstacles = 64;
    static Vector2 obstaclePosStorage[kMaxTouchObstacles]{};
    static Vector2 obstacleSizeStorage[kMaxTouchObstacles]{};
    Vector2 *ObstaclePos = obstaclePosStorage;
    Vector2 *ObstacleSize = obstacleSizeStorage;
    int ObstacleCount = 0;
    
    std::vector<std::pair<Vector2, Vector2>> swipeActions;
    
        
    void Upload() {
        std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
        if (!initialized.load(std::memory_order_acquire) || readOnly || nowfd < 0) {
            return;
        }
        int tmpCnt = 0, tmpCnt2 = 0;
        for (auto &device: devices) {
            for (auto &finger: device.Finger) {
                if (finger.isDown) {
                    if (tmpCnt2++ > 20) {
                        goto finish;
                    }
                    input.event[tmpCnt].type = EV_ABS;
                    input.event[tmpCnt].code = ABS_X;
                    input.event[tmpCnt].value = (int) finger.pos.x;
                    tmpCnt++;

                    input.event[tmpCnt].type = EV_ABS;
                    input.event[tmpCnt].code = ABS_Y;
                    input.event[tmpCnt].value = (int) finger.pos.y;
                    tmpCnt++;

                    input.event[tmpCnt].type = EV_ABS;
                    input.event[tmpCnt].code = ABS_MT_POSITION_X;
                    input.event[tmpCnt].value = (int) finger.pos.x;
                    tmpCnt++;

                    input.event[tmpCnt].type = EV_ABS;
                    input.event[tmpCnt].code = ABS_MT_POSITION_Y;
                    input.event[tmpCnt].value = (int) finger.pos.y;
                    tmpCnt++;

                    input.event[tmpCnt].type = EV_ABS;
                    input.event[tmpCnt].code = ABS_MT_TRACKING_ID;
                    input.event[tmpCnt].value = finger.id;
                    tmpCnt++;

                    input.event[tmpCnt].type = EV_SYN;
                    input.event[tmpCnt].code = SYN_MT_REPORT;
                    input.event[tmpCnt].value = 0;
                    tmpCnt++;
                }
            }
        }
        finish:
        bool is = false;
        if (tmpCnt == 0) {
            input.event[tmpCnt].type = EV_SYN;
            input.event[tmpCnt].code = SYN_MT_REPORT;
            input.event[tmpCnt].value = 0;
            tmpCnt++;
            if (!uploadFirstDown) {
                uploadFirstDown = true;
                input.event[tmpCnt].type = EV_KEY;
                input.event[tmpCnt].code = BTN_TOUCH;
                input.event[tmpCnt].value = 0;
                tmpCnt++;
                input.event[tmpCnt].type = EV_KEY;
                input.event[tmpCnt].code = BTN_TOOL_FINGER;
                input.event[tmpCnt].value = 0;
                tmpCnt++;
            }
        } else {
            is = true;
        }
        input.event[tmpCnt].type = EV_SYN;
        input.event[tmpCnt].code = SYN_REPORT;
        input.event[tmpCnt].value = 0;
        tmpCnt++;

        if (is && uploadFirstDown) {
            uploadFirstDown = false;
            write(nowfd, &input, sizeof(struct input_event) * (tmpCnt + 2));
        } else {
            write(nowfd, input.event, sizeof(struct input_event) * tmpCnt);
        }
    }

    void UploadYB() __attribute__((hot, flatten)) {
        std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
        if (!initialized.load(std::memory_order_acquire) || readOnly || nowfd < 0) {
            return;
        }
        // 编译器优化提示：热点函数，内联展开
        
        // 预分配静态缓冲区，避免动态分配
        static thread_local input_event fastEvents[64] __attribute__((aligned(64)));
        static thread_local bool ybFirstDown = true;
        
        // 使用寄存器变量提高访问速度
        int tmpCnt = 0;
        int fingerCount = 0;
        
        // 预计算常量，避免重复计算
        constexpr int MAX_FINGERS_PER_FRAME = 20;
        
        // 快速路径：直接访问第一个设备（最常见情况）
        if (likely(!devices.empty())) {
            auto &primaryDevice = devices[0];
            auto *fingers = primaryDevice.Finger;
            
            // 使用指针算术和批量处理
            for (int i = 0; i < 10 && fingerCount < MAX_FINGERS_PER_FRAME; ++i) {
                auto &finger = fingers[i];
                
                if (likely(finger.isDown)) {
                    // 预取下一个finger到缓存
                    __builtin_prefetch(&fingers[i + 1], 0, 3);
                    
                    // 批量填充事件，减少分支
                    auto *eventBase = &fastEvents[tmpCnt];
                    
                    // 使用结构体初始化，编译器优化为批量赋值
                    *eventBase++ = {.type = EV_ABS, .code = ABS_X, .value = (int)finger.pos.x};
                    *eventBase++ = {.type = EV_ABS, .code = ABS_Y, .value = (int)finger.pos.y};
                    *eventBase++ = {.type = EV_ABS, .code = ABS_MT_POSITION_X, .value = (int)finger.pos.x};
                    *eventBase++ = {.type = EV_ABS, .code = ABS_MT_POSITION_Y, .value = (int)finger.pos.y};
                    *eventBase++ = {.type = EV_ABS, .code = ABS_MT_TRACKING_ID, .value = finger.id};
                    *eventBase = {.type = EV_SYN, .code = SYN_MT_REPORT, .value = 0};
                    
                    tmpCnt += 6;
                    if (unlikely(++fingerCount >= MAX_FINGERS_PER_FRAME)) break;
                }
            }
            
            // 处理其他设备（如果存在）
            for (size_t deviceIdx = 1; deviceIdx < devices.size() && fingerCount < MAX_FINGERS_PER_FRAME; ++deviceIdx) {
                auto &device = devices[deviceIdx];
                for (auto &finger : device.Finger) {
                    if (finger.isDown) {
                        auto *eventBase = &fastEvents[tmpCnt];
                        
                        *eventBase++ = {.type = EV_ABS, .code = ABS_X, .value = (int)finger.pos.x};
                        *eventBase++ = {.type = EV_ABS, .code = ABS_Y, .value = (int)finger.pos.y};
                        *eventBase++ = {.type = EV_ABS, .code = ABS_MT_POSITION_X, .value = (int)finger.pos.x};
                        *eventBase++ = {.type = EV_ABS, .code = ABS_MT_POSITION_Y, .value = (int)finger.pos.y};
                        *eventBase++ = {.type = EV_ABS, .code = ABS_MT_TRACKING_ID, .value = finger.id};
                        *eventBase = {.type = EV_SYN, .code = SYN_MT_REPORT, .value = 0};
                        
                        tmpCnt += 6;
                        if (unlikely(++fingerCount >= MAX_FINGERS_PER_FRAME)) goto fast_finish;
                    }
                }
            }
        }
        
        fast_finish:
        // 快速处理无触摸情况
        if (unlikely(tmpCnt == 0)) {
            if (likely(!ybFirstDown)) {
                // 预设的静态事件，避免重复构造
                static const input_event emptyEvents[] = {
                    {.type = EV_SYN, .code = SYN_MT_REPORT, .value = 0},
                    {.type = EV_KEY, .code = BTN_TOUCH, .value = 0},
                    {.type = EV_KEY, .code = BTN_TOOL_FINGER, .value = 0},
                    {.type = EV_SYN, .code = SYN_REPORT, .value = 0}
                };
                ybFirstDown = true;
                // 单次写入，减少系统调用
                write(nowfd, emptyEvents, sizeof(emptyEvents));
                return;
            } else {
                fastEvents[0] = {.type = EV_SYN, .code = SYN_MT_REPORT, .value = 0};
                tmpCnt = 1;
            }
        }
        
        // 添加同步事件
        fastEvents[tmpCnt] = {.type = EV_SYN, .code = SYN_REPORT, .value = 0};
        tmpCnt++;
        
        // 快速写入路径
        if (likely(fingerCount > 0 && ybFirstDown)) {
            // 首次触摸：写入down事件 + 触摸事件
            ybFirstDown = false;
            
            // 使用vectored I/O减少系统调用
            struct iovec iov[2] = {
                {.iov_base = &input.downEvent, .iov_len = sizeof(input.downEvent)},
                {.iov_base = fastEvents, .iov_len = sizeof(input_event) * tmpCnt}
            };
            writev(nowfd, iov, 2);
        } else {
            // 单次写入
            write(nowfd, fastEvents, sizeof(input_event) * tmpCnt);
        }
    }

    // 新增：超高频率Upload函数（无安全检查版本）
    void UltraFastUpload() __attribute__((hot)) {
        std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
        if (!initialized.load(std::memory_order_acquire) || readOnly || nowfd < 0) {
            return;
        }
        // 极致性能版本：假设只有一个设备，最多3个手指
        static thread_local input_event ultraEvents[32] __attribute__((aligned(64)));
        static thread_local bool ultraFirstDown = true;
        
        int cnt = 0;
        auto &finger0 = devices[0].Finger[0];
        auto &finger1 = devices[0].Finger[1];
        auto &finger2 = devices[0].Finger[2];
        
        // 展开循环，减少分支预测失败
        if (finger0.isDown) {
            ultraEvents[cnt].type = EV_ABS;
            ultraEvents[cnt].code = ABS_MT_POSITION_X;
            ultraEvents[cnt].value = static_cast<__s32>(finger0.pos.x);
            cnt++;
            
            ultraEvents[cnt].type = EV_ABS;
            ultraEvents[cnt].code = ABS_MT_POSITION_Y;
            ultraEvents[cnt].value = static_cast<__s32>(finger0.pos.y);
            cnt++;
            
            ultraEvents[cnt].type = EV_ABS;
            ultraEvents[cnt].code = ABS_MT_TRACKING_ID;
            ultraEvents[cnt].value = static_cast<__s32>(finger0.id);
            cnt++;
            
            ultraEvents[cnt].type = EV_SYN;
            ultraEvents[cnt].code = SYN_MT_REPORT;
            ultraEvents[cnt].value = 0;
            cnt++;
        }
        if (finger1.isDown) {
            ultraEvents[cnt].type = EV_ABS;
            ultraEvents[cnt].code = ABS_MT_POSITION_X;
            ultraEvents[cnt].value = static_cast<__s32>(finger1.pos.x);
            cnt++;
            
            ultraEvents[cnt].type = EV_ABS;
            ultraEvents[cnt].code = ABS_MT_POSITION_Y;
            ultraEvents[cnt].value = static_cast<__s32>(finger1.pos.y);
            cnt++;
            
            ultraEvents[cnt].type = EV_ABS;
            ultraEvents[cnt].code = ABS_MT_TRACKING_ID;
            ultraEvents[cnt].value = static_cast<__s32>(finger1.id);
            cnt++;
            
            ultraEvents[cnt].type = EV_SYN;
            ultraEvents[cnt].code = SYN_MT_REPORT;
            ultraEvents[cnt].value = 0;
            cnt++;
        }
        if (finger2.isDown) {
            ultraEvents[cnt].type = EV_ABS;
            ultraEvents[cnt].code = ABS_MT_POSITION_X;
            ultraEvents[cnt].value = static_cast<__s32>(finger2.pos.x);
            cnt++;
            
            ultraEvents[cnt].type = EV_ABS;
            ultraEvents[cnt].code = ABS_MT_POSITION_Y;
            ultraEvents[cnt].value = static_cast<__s32>(finger2.pos.y);
            cnt++;
            
            ultraEvents[cnt].type = EV_ABS;
            ultraEvents[cnt].code = ABS_MT_TRACKING_ID;
            ultraEvents[cnt].value = static_cast<__s32>(finger2.id);
            cnt++;
            
            ultraEvents[cnt].type = EV_SYN;
            ultraEvents[cnt].code = SYN_MT_REPORT;
            ultraEvents[cnt].value = 0;
            cnt++;
        }
        
        if (cnt == 0) {
            if (!ultraFirstDown) {
                ultraFirstDown = true;
                // 创建简单的结束事件
                input_event endEvents[4];
                endEvents[0].type = EV_SYN;
                endEvents[0].code = SYN_MT_REPORT;
                endEvents[0].value = 0;
                
                endEvents[1].type = EV_KEY;
                endEvents[1].code = BTN_TOUCH;
                endEvents[1].value = 0;
                
                endEvents[2].type = EV_KEY;
                endEvents[2].code = BTN_TOOL_FINGER;
                endEvents[2].value = 0;
                
                endEvents[3].type = EV_SYN;
                endEvents[3].code = SYN_REPORT;
                endEvents[3].value = 0;
                
                write(nowfd, endEvents, sizeof(endEvents));
                return;
            }
            ultraEvents[cnt].type = EV_SYN;
            ultraEvents[cnt].code = SYN_MT_REPORT;
            ultraEvents[cnt].value = 0;
            cnt++;
        }
        
        ultraEvents[cnt].type = EV_SYN;
        ultraEvents[cnt].code = SYN_REPORT;
        ultraEvents[cnt].value = 0;
        cnt++;
        
        if (cnt > 1 && ultraFirstDown) {
            ultraFirstDown = false;
            write(nowfd, &input.downEvent, sizeof(input.downEvent));
        }
        
        write(nowfd, ultraEvents, sizeof(input_event) * cnt);
    }

    /*void *TypeB(void *arg) {
        int i = (int) (long) arg;
        Device &device = devices[i];
        int latest = 0;
        input_event inputEvent[64]{0};

        while (Touch_initialized) {
            auto readSize = (int32_t) read(origfd[i], inputEvent, sizeof(inputEvent));
            if (readSize <= 0 || (readSize % sizeof(input_event)) != 0) {
                continue;
            }
            size_t count = size_t(readSize) / sizeof(input_event);
            for (size_t j = 0; j < count; j++) {
                input_event &ie = inputEvent[j];
                if (latest < 0)
                    latest = 0;
                if (latest >= 10)
                    continue;
                if (ie.code == ABS_MT_TRACKING_ID) {
                    if (ie.value < 0) {
                        Finger[i][latest].isDown = false;
                    } else {
                        Finger[i][latest].isDown = true;
                    }
                    Finger[i][latest].id = (i * 2 + 1) * maxF + ie.value;
                    continue;
                }
                if (ie.code == ABS_MT_POSITION_X) {
                    Finger[i][latest].isDown = true;
                    Finger[i][latest].x = (int) (ie.value * S2TX);
                    continue;
                }
                if (ie.code == ABS_MT_POSITION_Y) {
                    Finger[i][latest].isDown = true;
                    Finger[i][latest].y = (int) (ie.value * S2TY);
                    continue;
                }
                if (ie.code == SYN_MT_REPORT) {
                    latest += 1;
                    continue;
                }
                if (ie.code == SYN_REPORT) {
                    Upload();
                    memset(&Finger[i][0], 0, sizeof(Finger) * 10);
                    latest = -1;
                    continue;
                }
            }
        }
        return nullptr;
    }*/

    static void *TypeA(void *arg) {
        const std::size_t i = static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(arg));
        if (i >= devices.size()) {
            return nullptr;
        }
        Device &device = devices[i];
        int latest = 0;
        input_event inputEvent[64]{0};        
        
        // 专业触控采样率控制系统初始化
        int lastSampleRate = config.touch_sample_rate;
        {
            std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
            rateController.updateRateLimit(lastSampleRate);
        }
        
        // 事件处理循环
        while (initialized.load(std::memory_order_acquire)) {
            // 动态更新采样率参数
            {
                std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
                if (lastSampleRate != config.touch_sample_rate) {
                    lastSampleRate = config.touch_sample_rate;
                    rateController.updateRateLimit(lastSampleRate);
                }
                rateController.adaptiveAdjustment();
            }
            //auto pos = Touch::Touch2Screen(device.Finger[latest].pos);                
            auto readSize = (int32_t) read(device.fd, inputEvent, sizeof(inputEvent));
            if (readSize <= 0) {
                if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
                    usleep(1000);
                }
                continue;
            }
            if ((readSize % sizeof(input_event)) != 0) {
                continue;
            }
            size_t count = size_t(readSize) / sizeof(input_event);
            std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);

            for (size_t j = 0; j < count; j++) {
                input_event &ie = inputEvent[j];
                if (ie.type == EV_ABS) {
                    if (ie.code == ABS_MT_SLOT) {
                        latest = ie.value;
                        continue;
                    }
                    if (latest < 0 || latest >= maxF) {
                        continue;
                    }
                    if (ie.code == ABS_MT_TRACKING_ID) {
                        if (ie.value == -1) {
                            device.Finger[latest].isDown = false;


                        } else {
                            device.Finger[latest].id = (i * 2 + 1) * maxF + latest;
                            device.Finger[latest].isDown = true;
                            
                            
                        }
                        continue;
                    }
                    if (ie.code == ABS_MT_POSITION_X) {
                        device.Finger[latest].id = (i * 2 + 1) * maxF + latest;
                        device.Finger[latest].pos.x = (float)ie.value * device.S2TX;
                        device.Finger[latest].isTmpDown = true;
                        continue;
                    }
                    if (ie.code == ABS_MT_POSITION_Y) {
                        device.Finger[latest].id = (i * 2 + 1) * maxF + latest;
                        device.Finger[latest].pos.y = (float)ie.value * device.S2TY;
                        device.Finger[latest].isTmpDown = true;
                        continue;
                    }
                    if (ie.code == ABS_MT_TOUCH_MAJOR)
				    {
					device.Finger[latest].id = (i * 2 + 1) * maxF + latest;
					device.Finger[latest].size1 = ie.value;
					device.Finger[latest].isTmpDown = true;
					continue;
				    }
				    if (ie.code == ABS_MT_WIDTH_MAJOR)
				    {
					device.Finger[latest].id = (i * 2 + 1) * maxF + latest;
					device.Finger[latest].size1 = ie.value;
					device.Finger[latest].isTmpDown = true;
					continue;
				    }
				    if (ie.code == ABS_MT_TOUCH_MINOR)
				    {
					device.Finger[latest].id = (i * 2 + 1) * maxF + latest;
					device.Finger[latest].size1 = ie.value;
					device.Finger[latest].isTmpDown = true;
					continue;
				    }
                }
                if (ie.type == EV_SYN && ie.code == SYN_REPORT) {
                    if (latest < 0 || latest >= maxF) {
                        continue;
                    }

                    bool IsObstacle = false;
                    auto &latestFinger = device.Finger[latest];
                    if (latestFinger.isDown) {
                        auto pos = Touch2Screen(latestFinger.pos);
                        if (pos.y > (float)abs_ScreenY / 4 && pos.x > (float)abs_ScreenX / 2) {
                            CurrentPos = Vector2{pos.x, pos.y};
                        }
                        if (FirstPos.x == 0.0f && FirstPos.y == 0.0f) {
                            FirstPos = CurrentPos;
                        }
                        for (int obstacleIndex = 0; obstacleIndex < ObstacleCount; ++obstacleIndex) {
                            IsObstacle = (pos.x >= ObstaclePos[obstacleIndex].x &&
                                          pos.x <= ObstaclePos[obstacleIndex].x + ObstacleSize[obstacleIndex].x) &&
                                         (pos.y >= ObstaclePos[obstacleIndex].y &&
                                          pos.y <= ObstaclePos[obstacleIndex].y + ObstacleSize[obstacleIndex].y);
                            if (IsObstacle) break;
                        }
                    } else if (!isAimDown && FirstPos.x != 0.0f && FirstPos.y != 0.0f &&
                               downPos.x != 0.0f && downPos.y != 0.0f) {
                        FirstPos.zero();
                    }

                    bool anyFingerDown = false;
                    Vector2 mousePos = Touch2Screen(latestFinger.pos);
                    for (const auto &finger : device.Finger) {
                        if (finger.isDown) {
                            anyFingerDown = true;
                            mousePos = Touch2Screen(finger.pos);
                            break;
                        }
                    }
                    {
                        std::lock_guard<std::mutex> inputGuard(pendingInputMutex);
                        pendingMousePos = mousePos;
                        pendingMouseDown = anyFingerDown;
                        pendingMouseValid = true;
                    }

                    bool shouldProcessEvent = true;
                    auto currentTime = std::chrono::high_resolution_clock::now();
                    
                    if (config.touch_rate_limit_enable) {
                        // 创建触摸事件
                        TouchEvent touchEvent;
                        touchEvent.timestamp = currentTime;
                        touchEvent.isDown = device.Finger[latest].isDown;
                        touchEvent.id = device.Finger[latest].id;
                        touchEvent.pos = Touch2Screen(device.Finger[latest].pos);
                        
                        // 添加到缓冲区
                        if (rateController.addEvent(touchEvent)) {
                            // 尝试处理事件
                            TouchEvent processedEvent;
                            if (rateController.processNextEvent(processedEvent)) {
                                // 根据配置决定是否使用插值优化位置
                                if (processedEvent.isDown && config.touch_interpolation_enable) {
                                    Vector2 optimizedPos = rateController.interpolatePosition(processedEvent.pos, currentTime);
                                    rateController.recordValidPosition(optimizedPos, currentTime);
                                } else if (processedEvent.isDown) {
                                    // 不使用插值，仅记录原始位置
                                    rateController.recordValidPosition(processedEvent.pos, currentTime);
                                }
                                shouldProcessEvent = true;
                            } else {
                                shouldProcessEvent = false; // 被限流跳过
                            }
                        } else {
                            shouldProcessEvent = false; // 缓冲区满，丢弃事件
                        }
                        
                        // 动态更新自适应模式设置
                        if (rateController.adaptiveMode != config.touch_adaptive_mode) {
                            rateController.adaptiveMode = config.touch_adaptive_mode;
                        }
                        if (abs(rateController.adaptiveThreshold - config.touch_adaptive_threshold) > 0.01) {
                            rateController.adaptiveThreshold = config.touch_adaptive_threshold;
                        }
                    }
                    
                    // 兼容性统计更新（用于UI显示）
                    if (shouldProcessEvent) {
                        touch_event_counter++;
                    }
                    auto fps_current_time = std::chrono::steady_clock::now();
                    auto fps_elapsed = std::chrono::duration_cast<std::chrono::seconds>(fps_current_time - fps_calc_time);
                    if (fps_elapsed.count() >= 1) {
                        actual_touch_fps = touch_event_counter;
                        touch_event_counter = 0;
                        fps_calc_time = fps_current_time;
                    }
                    
                    // 只有通过采样率控制的事件才会被处理
                    if (shouldProcessEvent && !readOnly) {
                        if (callback) {
                            callback(&devices);
                        } else {
                            Upload();
                        }
                    }
                    continue;
                }                               
            }
        
            

        }
        return nullptr;
    }

    static bool checkDeviceIsTouch(int fd) {
        std::array<uint8_t, (ABS_MAX / 8) + 1> bits{};
        const int bytes = ioctl(fd, EVIOCGBIT(EV_ABS, bits.size()), bits.data());
        if (bytes <= 0) {
            return false;
        }

        const auto hasAbsCode = [&](int code) {
            const std::size_t byteIndex = static_cast<std::size_t>(code / 8);
            return byteIndex < bits.size() && (bits[byteIndex] & (1u << (code % 8))) != 0;
        };
        if (!hasAbsCode(ABS_MT_SLOT) || !hasAbsCode(ABS_MT_POSITION_X) ||
            !hasAbsCode(ABS_MT_POSITION_Y)) {
            return false;
        }

        input_absinfo absX{};
        input_absinfo absY{};
        input_absinfo absSlot{};
        return ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &absX) == 0 &&
               ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &absY) == 0 &&
               ioctl(fd, EVIOCGABS(ABS_MT_SLOT), &absSlot) == 0 &&
               absX.maximum > absX.minimum && absY.maximum > absY.minimum &&
               absSlot.maximum >= absSlot.minimum;
    }

    bool Init(const Vector2 &s, bool p_readOnly) {
        Close();
        readOnly = p_readOnly;

        Vector2 size = s;
        if (size.x <= 0.0f || size.y <= 0.0f) {
            return false;
        }
        screenSize = size.x > size.y ? size : Vector2{size.y, size.x};

        DIR *dir = opendir("/dev/input/");
        if (!dir) {
            return false;
        }

        dirent *ptr = nullptr;
        char temp[256]{};
        while ((ptr = readdir(dir)) != nullptr) {
            if (strncmp(ptr->d_name, "event", 5) != 0) {
                continue;
            }

            snprintf(temp, sizeof(temp), "/dev/input/%s", ptr->d_name);
            const int openFlags = (readOnly ? O_RDONLY : O_RDWR) | O_NONBLOCK | O_CLOEXEC;
            int fd = open(temp, openFlags);
            if (fd < 0) {
                continue;
            }

            Device device{};
            if (checkDeviceIsTouch(fd) &&
                ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &device.absX) == 0 &&
                ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &device.absY) == 0) {
                device.fd = fd;
                devices.push_back(device);
            } else {
                close(fd);
            }
        }
        closedir(dir);

        if (devices.empty()) {
            return false;
        }

        const int screenX = devices[0].absX.maximum;
        const int screenY = devices[0].absY.maximum;
        if (screenX <= 0 || screenY <= 0) {
            Close();
            return false;
        }

        if (!readOnly) {
            uinput_user_dev ui_dev{};
            nowfd = open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
            if (nowfd < 0) {
                nowfd = open("/dev/input/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
            }
            if (nowfd < 0) {
                Close();
                return false;
            }

            char randomName[32]{};
            genRandomString(randomName, sizeof(randomName));
            strncpy(ui_dev.name, randomName, UINPUT_MAX_NAME_SIZE - 1);
            ui_dev.name[UINPUT_MAX_NAME_SIZE - 1] = '\0';

            input_id id{};
            if (ioctl(devices[0].fd, EVIOCGID, &id) == 0) {
                ui_dev.id = id;
            }

            ioctl(nowfd, UI_SET_PROPBIT, INPUT_PROP_DIRECT);
            ioctl(nowfd, UI_SET_EVBIT, EV_ABS);
            ioctl(nowfd, UI_SET_ABSBIT, ABS_X);
            ioctl(nowfd, UI_SET_ABSBIT, ABS_Y);
            ioctl(nowfd, UI_SET_ABSBIT, ABS_MT_POSITION_X);
            ioctl(nowfd, UI_SET_ABSBIT, ABS_MT_POSITION_Y);
            ioctl(nowfd, UI_SET_ABSBIT, ABS_MT_TRACKING_ID);
            ioctl(nowfd, UI_SET_EVBIT, EV_SYN);
            ioctl(nowfd, UI_SET_EVBIT, EV_KEY);
            ioctl(nowfd, UI_SET_KEYBIT, BTN_TOOL_FINGER);
            ioctl(nowfd, UI_SET_KEYBIT, BTN_TOUCH);

            std::array<uint8_t, (KEY_MAX / 8) + 1> keyBits{};
            const int keyBytes = ioctl(devices[0].fd, EVIOCGBIT(EV_KEY, keyBits.size()), keyBits.data());
            if (keyBytes > 0) {
                for (int code = 0; code <= KEY_MAX; ++code) {
                    const std::size_t byteIndex = static_cast<std::size_t>(code / 8);
                    if ((keyBits[byteIndex] & (1u << (code % 8))) == 0 ||
                        code == BTN_TOUCH || code == BTN_TOOL_FINGER) {
                        continue;
                    }
                    ioctl(nowfd, UI_SET_KEYBIT, code);
                }
            }

            genRandomString(randomName, sizeof(randomName));
            ioctl(nowfd, UI_SET_PHYS, randomName);

            ui_dev.absmin[ABS_MT_POSITION_X] = 0;
            ui_dev.absmax[ABS_MT_POSITION_X] = screenX;
            ui_dev.absmin[ABS_MT_POSITION_Y] = 0;
            ui_dev.absmax[ABS_MT_POSITION_Y] = screenY;
            ui_dev.absmin[ABS_X] = 0;
            ui_dev.absmax[ABS_X] = screenX;
            ui_dev.absmin[ABS_Y] = 0;
            ui_dev.absmax[ABS_Y] = screenY;
            ui_dev.absmin[ABS_MT_TRACKING_ID] = 0;
            ui_dev.absmax[ABS_MT_TRACKING_ID] = 65535;

            if (write(nowfd, &ui_dev, sizeof(ui_dev)) != sizeof(ui_dev) ||
                ioctl(nowfd, UI_DEV_CREATE) != 0) {
                Close();
                return false;
            }

            for (auto &device : devices) {
                if (ioctl(device.fd, EVIOCGRAB, GRAB) != 0) {
                    close(device.fd);
                    device.fd = -1;
                }
            }
            devices.erase(std::remove_if(devices.begin(), devices.end(),
                                         [](const Device &device) { return device.fd < 0; }),
                          devices.end());
            if (devices.empty()) {
                Close();
                return false;
            }
        }

        if (size.x > size.y) {
            std::swap(size.x, size.y);
        }
        if (otherTouch) {
            std::swap(size.x, size.y);
        }
        if (size.x <= 0.0f || size.y <= 0.0f) {
            Close();
            return false;
        }
        touch_scale.x = (float)screenX / size.x;
        touch_scale.y = (float)screenY / size.y;

        for (auto &device : devices) {
            if (device.absX.maximum <= 0 || device.absY.maximum <= 0) {
                Close();
                return false;
            }
            device.S2TX = (float)screenX / (float)device.absX.maximum;
            device.S2TY = (float)screenY / (float)device.absY.maximum;
        }

        initialized.store(true, std::memory_order_release);
        workerThreads.clear();
        workerThreads.reserve(devices.size());
        for (std::size_t i = 0; i < devices.size(); ++i) {
            pthread_t thread{};
            if (pthread_create(&thread, nullptr, TypeA,
                               reinterpret_cast<void *>(static_cast<std::uintptr_t>(i))) != 0) {
                Close();
                return false;
            }
            workerThreads.push_back(thread);
        }

        return true;
    }

    void Close() {
        initialized.store(false, std::memory_order_release);

        for (pthread_t thread : workerThreads) {
            if (!pthread_equal(thread, pthread_self())) {
                pthread_join(thread, nullptr);
            }
        }
        workerThreads.clear();

        std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
        for (auto &device : devices) {
            if (device.fd < 0) {
                continue;
            }
            if (!readOnly) {
                ioctl(device.fd, EVIOCGRAB, UNGRAB);
            }
            close(device.fd);
            device.fd = -1;
        }
        devices.clear();

        if (nowfd >= 0) {
            ioctl(nowfd, UI_DEV_DESTROY);
            close(nowfd);
            nowfd = -1;
        }

        memset(input.event, 0, sizeof(input.event));
        uploadFirstDown = true;
        touch_scale = Vector2{1.0f, 1.0f};
        {
            std::lock_guard<std::mutex> inputGuard(pendingInputMutex);
            pendingMousePos = Vector2{};
            pendingMouseDown = false;
            pendingMouseValid = true;
        }
    }

    static bool IsManagedTouchPointer(const touchObj *touch) {
        if (!touch) {
            return false;
        }
        for (const auto &device : devices) {
            for (const auto &finger : device.Finger) {
                if (&finger == touch) {
                    return true;
                }
            }
        }
        return false;
    }

    void Down(float x, float y) {
        std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
        if (!initialized.load(std::memory_order_acquire) || readOnly || devices.empty()) {
            return;
        }
        touchObj &touch = devices[0].Finger[9];
        touch.id = 8;
        touch.pos = Vector2(x, y) * touch_scale;
        touch.isDown = true;
        touch.size1 = 8;
        touch.size2 = 8;
        touch.size3 = 8;
        Upload();
    }

    void Move(touchObj *touch, float x, float y) {
        std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
        if (!initialized.load(std::memory_order_acquire) || readOnly ||
            !IsManagedTouchPointer(touch)) {
            return;
        }
        touch->pos = Vector2(x, y) * touch_scale;
        Upload();
    }
    
    void Swipe(const Vector2 &startPos, const Vector2 &endPos, int duration_ms) {
        if (duration_ms <= 0) {
            return;
        }
        Down(startPos.x, startPos.y);
        std::this_thread::sleep_for(std::chrono::milliseconds(duration_ms / 2));
        Up();
        std::this_thread::sleep_for(std::chrono::milliseconds(duration_ms / 2));

        constexpr int steps = 10;
        float stepDuration = duration_ms / (float)steps;
        Vector2 stepDelta = (endPos - startPos) / steps;
        for (int i = 1; i < steps; i++) {
            Down(startPos.x + stepDelta.x * i, startPos.y + stepDelta.y * i);
            std::this_thread::sleep_for(std::chrono::milliseconds((int)stepDuration));
            Up();
        }
    }

    void Move(float x, float y) {
        std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
        if (!initialized.load(std::memory_order_acquire) || readOnly || devices.empty()) {
            return;
        }
        touchObj &touch = devices[0].Finger[9];
        touch.pos = Vector2(x, y) * touch_scale;
        touch.isDown = true;
        Upload();
    }

    void Up() {
        std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
        if (!initialized.load(std::memory_order_acquire) || readOnly || devices.empty()) {
            return;
        }
        touchObj &touch = devices[0].Finger[9];
        touch.isDown = false;
        Upload();
    }
    
    void SetTouchObstacle(Vector2 *Pos, Vector2 *Size, int Count) {
        std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
        if (!Pos || !Size || Count <= 0) {
            ObstacleCount = 0;
            return;
        }
        ObstacleCount = std::min(Count, kMaxTouchObstacles);
        for (int i = 0; i < ObstacleCount; ++i) {
            ObstaclePos[i] = Pos[i];
            ObstacleSize[i] = Size[i];
        }
    }

    void SetCallBack(const std::function<void(std::vector<Device> *)> &cb) {
        std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
        callback = cb;
    }

    void SyncImGuiInput() {
        Vector2 mousePos{};
        bool mouseDown = false;
        bool valid = false;
        {
            std::lock_guard<std::mutex> inputGuard(pendingInputMutex);
            mousePos = pendingMousePos;
            mouseDown = pendingMouseDown;
            valid = pendingMouseValid;
            pendingMouseValid = false;
        }
        if (!valid || ImGui::GetCurrentContext() == nullptr) {
            return;
        }

        ImGuiIO &io = ImGui::GetIO();
        io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
        io.AddMousePosEvent(mousePos.x, mousePos.y);
        io.AddMouseButtonEvent(0, mouseDown);
    }

    Vector2 Touch2Screen(const Vector2 &coord) {
        float x = coord.x, y = coord.y;
        const float scaleX = std::fabs(touch_scale.x) > 0.0001f ? touch_scale.x : 1.0f;
        const float scaleY = std::fabs(touch_scale.y) > 0.0001f ? touch_scale.y : 1.0f;
        float xt = x / scaleX;
        float yt = y / scaleY;

        if (otherTouch) {
            switch (orientation) {
                case 1:
                    x = xt;
                    y = yt;
                    break;
                case 2:
                    y = yt;
                    x = screenSize.y - xt;
                    break;
                case 3:
                    x = screenSize.y - xt;
                    y = screenSize.x - yt;
                    break;
                default:
                    y = xt;
                    x = screenSize.y - yt;
                    break;
            }
        } else {
            switch (orientation) {
                case 1:
                    x = yt;
                    y = screenSize.y - xt;
                    break;
                case 2:
                    x = screenSize.y - xt;
                    y = screenSize.x - yt;
                    break;
                case 3:
                    y = xt;
                    x = screenSize.x - yt;
                    break;
                default:
                    x = xt;
                    y = yt;
                    break;
            }
        }
        return {x, y};
    }

    Vector2 Screen2Touch(const Vector2 &screenCoord) {
    float x = screenCoord.x;
    float y = screenCoord.y;
    float xt, yt;

    if (otherTouch) {
        switch (orientation) {
            case 1:
                // 原逻辑：x=xt, y=yt
                xt = x;
                yt = y;
                break;
            case 2:
                // 原逻辑：y=yt, x=screenSize.y - xt → xt=screenSize.y - x, yt=y
                xt = screenSize.y - x;
                yt = y;
                break;
            case 3:
                // 原逻辑：x=screenSize.y - xt, y=screenSize.x - yt → xt=screenSize.y - x, yt=screenSize.x - y
                xt = screenSize.y - x;
                yt = screenSize.x - y;
                break;
            default:
                // 原逻辑：y=xt, x=screenSize.y - yt → xt=y, yt=screenSize.y - x
                xt = y;
                yt = screenSize.y - x;
                break;
        }
    } else {
        switch (orientation) {
            case 1:
                // 原逻辑：x=yt, y=screenSize.y - xt → xt=screenSize.y - y, yt=x
                xt = screenSize.y - y;
                yt = x;
                break;
            case 2:
                // 原逻辑：x=screenSize.y - xt, y=screenSize.x - yt → xt=screenSize.y - x, yt=screenSize.x - y
                xt = screenSize.y - x;
                yt = screenSize.x - y;
                break;
            case 3:
                // 原逻辑：y=xt, x=screenSize.x - yt → xt=y, yt=screenSize.x - x
                xt = y;
                yt = screenSize.x - x;
                break;
            default:
                // 原逻辑：x=xt, y=yt
                xt = x;
                yt = y;
                break;
        }
    }

    // 应用缩放系数转换为设备坐标
    Vector2 touchCoord;
    touchCoord.x = xt * touch_scale.x;
    touchCoord.y = yt * touch_scale.y;
    return touchCoord;
    }

    Vector2 GetScale() {
        return touch_scale;
    }

    void setOrientation(int o) {
        orientation = o;
    }

    void setOtherTouch(bool p_otherTouch) {
        otherTouch = p_otherTouch;
    }
    

    
    
bool Touchpoint() {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    int count = 0;
    for (auto& device : Touch::devices) {
        for (auto& finger : device.Finger) {
            if (finger.isDown) {
                count++;
            }
        }
    }    
    return count >= 2 ? true : false;
}

bool FlyTouchpoint() {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    int count = 0;
    for (auto& device : Touch::devices) {
        for (auto& finger : device.Finger) {
            auto pos = Touch::Touch2Screen(finger.pos);           
            float rad = q2djl(Vector2{Fly.X, Fly.Y}, pos);
            
            if (rad < Fly.size) {
            //printf("CurrentPos %f %f\n",CurrentPos.x,CurrentPos.y);
            if (finger.isDown) {
                count++;
            }
            }
        }
    }
    return count >= 1;
}

bool AimTouchpoint() {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    int count = 0;
    for (auto& device : Touch::devices) {
        for (auto& finger : device.Finger) {
            auto pos = Touch::Touch2Screen(finger.pos);           
            float rad = q2djl(Vector2{Fly.X, Fly.Y}, pos);
            
            if (rad < Fly.size) {
            //printf("CurrentPos %f %f\n",CurrentPos.x,CurrentPos.y);
            if (finger.isDown) {
                count++;
            }
            }
        }
    }
    return count >= 1;
}

CardCDTouchInfo CardCDTouchpoint() {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    static bool wasDown = false;  // 上一帧是否按下
    static float downTime = 0.0f; // 按下的时间
    static int touchFingerID = -1; // 触摸的手指ID
    static Vector2 startTouchPos; // 滑动起点位置
    static Vector2 currentPos;    // 当前位置，用于跟踪移动
    
    CardCDTouchInfo result = {false, 0.0f, Vector2{0, 0}, Vector2{0, 0}};
    
    // 检查触摸区域
    for (auto& device : Touch::devices) {
        for (auto& finger : device.Finger) {
            // 转换坐标
            auto pos = Touch::Touch2Screen(finger.pos);           
            
            // 计算距离触发区域中心点的距离
            float rad = q2djl(Vector2{CardCD.X, CardCD.Y}, pos);
            
            // 如果当前按下，且之前没按下，检查是否在触发区域内
            if (finger.isDown && !wasDown && rad < CardCD.size) {
                    wasDown = true;
                    downTime = ImGui::GetTime();
                    touchFingerID = finger.id;
                    startTouchPos = pos; // 记录滑动起点位置
                    currentPos = pos;    // 初始化当前位置
                }
            // 如果手指按下并且是我们跟踪的手指，更新当前位置（不再检查是否在区域内）
                else if (finger.isDown && wasDown && finger.id == touchFingerID) {
                currentPos = pos; // 持续更新当前位置，允许滑动超出触发区域
                }
            // 如果之前按下，现在松开，且是同一个手指（不再检查是否在区域内）
                else if (!finger.isDown && wasDown && finger.id == touchFingerID) {
                    wasDown = false;
                    float upTime = ImGui::GetTime();
                    result.duration = upTime - downTime;
                    result.triggered = true;
                    result.startPos = startTouchPos; // 返回滑动起点位置
                    result.endPos = currentPos;      // 返回滑动终点位置
                    touchFingerID = -1;
            }
        }
    }
    
    return result;
}

bool Touchpoint4() {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    int count = 0;
    for (auto& device : Touch::devices) {
        for (auto& finger : device.Finger) {
            
            
            //printf("CurrentPos %f %f\n",CurrentPos.x,CurrentPos.y);
            if (finger.isDown) {
                count++;
            }
            
        }
    }
    return count >= 4;
}

bool Touchpoint5() {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    int count = 0;
    for (auto& device : Touch::devices) {
        for (auto& finger : device.Finger) {
            
            
            //printf("CurrentPos %f %f\n",CurrentPos.x,CurrentPos.y);
            if (finger.isDown) {
                count++;
            }
            
        }
    }
    return count >= 5;
}

void InjectVirtualTouch(int id, const Vector2& pos) {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    if (!initialized.load(std::memory_order_acquire) || readOnly || devices.empty()) {
        return;
    }
    for (auto& finger : devices[0].Finger) {
        if (!finger.isDown) {
            finger.id = id;
            finger.pos = pos * touch_scale;
            finger.isDown = true;
            finger.isVirtual = true;
            break;
        }
    }
}

int GetActualTouchFPS() {
    return actual_touch_fps.load(std::memory_order_relaxed);
}

// 获取专业触控统计信息
TouchRateStats GetTouchRateStats() {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    auto internalStats = rateController.getStats();
    TouchRateStats stats;
    stats.processRate = internalStats.processRate;
    stats.avgLatency = internalStats.avgLatency;
    stats.bufferedCount = internalStats.bufferedCount;
    stats.loadFactor = internalStats.loadFactor;
    stats.droppedEvents = internalStats.droppedEvents;
    return stats;
}

// 设置自适应模式
void SetAdaptiveMode(bool enable) {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    rateController.adaptiveMode = enable;
}

// 设置自适应阈值
void SetAdaptiveThreshold(double threshold) {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    rateController.adaptiveThreshold = std::max(0.5, std::min(0.99, threshold));
}

// 重置触控统计
void ResetTouchStats() {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    rateController.totalEvents = 0;
    rateController.processedEvents = 0;
    rateController.droppedEvents = 0;
    rateController.avgLatency = 0.0;
    rateController.statsResetTime = std::chrono::high_resolution_clock::now();
}

// 获取缓冲区状态
int GetTouchBufferUsage() {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    return rateController.bufferedCount;
}

// 强制处理所有缓冲事件（调试用）
void FlushTouchBuffer() {
    std::lock_guard<std::recursive_mutex> stateGuard(deviceStateMutex);
    TouchEvent event;
    while (rateController.processNextEvent(event)) {
        // 强制处理，不受令牌桶限制
    }
}






}


#define maxE 5
#define maxF 10
#define UNGRAB 0
#define GRAB 1

struct touchObj {
    bool occupy = false;
    bool isTmpDown = false;
    bool isDown = false;
    bool isUp = false;
    int x = 0;
    int y = 0;
    int id = 0;
    int size1 = 0;
    int size2 = 0;
    int size3 = 0;
};

struct targ {
    int fdNum;
    float S2TX;
    float S2TY;
};

static int Touch_orientation = 0;
static bool g_Initialized = true;
struct touchObj Finger[maxE][maxF];

static pthread_t touchloop;

static struct input_event event[128];
static struct input_event downEvent[2];
static int fdNum = 0, origfd[maxE], nowfd;


static float touch_s = 0.0f;

static ImVec2 touch_screen_size;

static ImVec2 screenSize;

static bool isFirstDown = true;



char *genRandomString(int length) {
    const char *charset = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    const size_t charsetSize = sizeof(charset) - 1;
    int i;
    char *string = (char *)calloc(length, sizeof(char));

    for (i = 0; i < length - 1; i++) {
        string[i] = charset[rand() % charsetSize];
    }
    string[length - 1] = '\0';

    return string;
}


ImVec2 rotatePointx(uint32_t orientation, ImVec2 mxy, ImVec2 wh) {
    if (orientation == 0) {
        return mxy;
    }
    ImVec2 xy(mxy.x, mxy.y);
    if (orientation == 3) {
        xy.x = (float) wh.y - mxy.y;
        xy.y = mxy.x;
    } else if (orientation == 2) {
        xy.x = (float) wh.x - mxy.x;
        xy.y = (float) wh.y - mxy.y;
    } else if (orientation == 1) {
        xy.x = mxy.y;
        xy.y = (float) wh.x - mxy.x;
    }
    return xy;
}

ImVec2 getTouchScreenDimension(int fd) {
    struct input_absinfo abs_x, abs_y;
    if (ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &abs_x) == -1 || ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &abs_y) == -1) {
        // 错误处理
        perror("Error getting touch screen dimensions");
        return ImVec2(0.0f, 0.0f); // 或者使用适当的默认值
    }

    return ImVec2(static_cast<float>(abs_x.maximum), static_cast<float>(abs_y.maximum));
}



void Upload() {
    const int MAX_EVENTS = 128;
    const int MAX_CONSECUTIVE_EVENTS = 10;
    int tmpCnt = 0, tmpCnt2 = 0, i, j;

    for (i = 0; i < fdNum; i++) {
        for (j = 0; j < maxF; j++) {
            if (Finger[i][j].isDown && tmpCnt2 <= MAX_CONSECUTIVE_EVENTS) {
                tmpCnt2++;

                // Fill event array with ABS_X, ABS_Y, ABS_MT_POSITION_X, ABS_MT_POSITION_Y, ABS_MT_TRACKING_ID events
                event[tmpCnt].type = EV_ABS;
                event[tmpCnt].code = ABS_X;
                event[tmpCnt].value = Finger[i][j].x;
                tmpCnt++;

                event[tmpCnt].type = EV_ABS;
                event[tmpCnt].code = ABS_Y;
                event[tmpCnt].value = Finger[i][j].y;
                tmpCnt++;

                event[tmpCnt].type = EV_ABS;
                event[tmpCnt].code = ABS_MT_POSITION_X;
                event[tmpCnt].value = Finger[i][j].x;
                tmpCnt++;

                event[tmpCnt].type = EV_ABS;
                event[tmpCnt].code = ABS_MT_POSITION_Y;
                event[tmpCnt].value = Finger[i][j].y;
                tmpCnt++;

                event[tmpCnt].type = EV_ABS;
                event[tmpCnt].code = ABS_MT_TRACKING_ID;
                event[tmpCnt].value = Finger[i][j].id;
                tmpCnt++;

                event[tmpCnt].type = EV_SYN;
                event[tmpCnt].code = SYN_MT_REPORT;
                event[tmpCnt].value = 0;
                tmpCnt++;
            }
        }
    }

    // Check if any events were added, if not, add SYN_MT_REPORT event
    if (tmpCnt == 0) {
        event[tmpCnt].type = EV_SYN;
        event[tmpCnt].code = SYN_MT_REPORT;
        event[tmpCnt].value = 0;
        tmpCnt++;

        // If it's the first touch, add BTN_TOUCH and BTN_TOOL_FINGER events
        if (!isFirstDown) {
            isFirstDown = true;
            event[tmpCnt].type = EV_KEY;
            event[tmpCnt].code = BTN_TOUCH;
            event[tmpCnt].value = 0;
            tmpCnt++;

            event[tmpCnt].type = EV_KEY;
            event[tmpCnt].code = BTN_TOOL_FINGER;
            event[tmpCnt].value = 0;
            tmpCnt++;
        }
    } else {
        // If not the first touch, write downEvent to nowfd
        if (isFirstDown) {
            isFirstDown = false;
            write(nowfd, downEvent, sizeof(downEvent));
        }
    }

    // Add SYN_REPORT event to event array
    event[tmpCnt].type = EV_SYN;
    event[tmpCnt].code = SYN_REPORT;
    event[tmpCnt].value = 0;
    tmpCnt++;

    // Write event array to nowfd
    write(nowfd, event, sizeof(struct input_event) * tmpCnt);
}

void *TypeA(void *arg) {
  targ tmp = *(targ *)arg;
  int i = tmp.fdNum;
  float S2TX = tmp.S2TX;
  float S2TY = tmp.S2TY;
  struct input_event ie;
  int latest = 0;
  for (;;) {
    ImGuiIO &io = ImGui::GetIO();
    if (read(origfd[i], &ie, sizeof(struct input_event))) {
      if (ie.type == EV_ABS) {
        if (ie.code == ABS_MT_SLOT) {
          latest = ie.value;
          continue;
        }
        if (ie.code == ABS_MT_TRACKING_ID) {
          if (ie.value == -1) {
            Finger[i][latest].isUp = true;
            Finger[i][latest].isDown = false;
            if (g_Initialized) {
              io.MouseDown[0] = false;
            }
          } else {
            Finger[i][latest].id = (i * 2 + 1) * maxF + latest;
            Finger[i][latest].isDown = true;
            if (g_Initialized) {
              io.MouseDown[0] = true;
            }
          }
          continue;
        }
        if (ie.code == ABS_MT_POSITION_X) {
          Finger[i][latest].id = (i * 2 + 1) * maxF + latest;
          Finger[i][latest].x = (int)(ie.value * S2TX);
          Finger[i][latest].isTmpDown = true;
          continue;
        }
        if (ie.code == ABS_MT_POSITION_Y) {
          Finger[i][latest].id = (i * 2 + 1) * maxF + latest;
          Finger[i][latest].y = (int)(ie.value * S2TY);
          Finger[i][latest].isTmpDown = true;
          continue;
        }
        if (ie.code == ABS_MT_TOUCH_MAJOR) {
          Finger[i][latest].id = (i * 2 + 1) * maxF + latest;
          Finger[i][latest].size1 = ie.value;
          Finger[i][latest].isTmpDown = true;
          continue;
        }
        if (ie.code == ABS_MT_WIDTH_MAJOR) {
          Finger[i][latest].id = (i * 2 + 1) * maxF + latest;
          Finger[i][latest].size2 = ie.value;
          Finger[i][latest].isTmpDown = true;
          continue;
        }
        if (ie.code == ABS_MT_TOUCH_MINOR) {
          Finger[i][latest].id = (i * 2 + 1) * maxF + latest;
          Finger[i][latest].size3 = ie.value;
          Finger[i][latest].isTmpDown = true;
          continue;
        }
      }
      if (g_Initialized) {
        struct input_event oneevent;
        ImVec2 point = rotatePointx(Touch_orientation, {(float)Finger[i][latest].x, (float)Finger[i][latest].y}, touch_screen_size);
        io.MousePos = ImVec2(point.x / touch_s, point.y / touch_s);
      }
      if (ie.type == EV_SYN && ie.code == SYN_REPORT) {
        if (Finger[i][latest].isTmpDown) {
          Upload();
        }
        continue;
      }
    }
  }
  return 0;
}
const static char *touchDebug = "/storage/emulated/0/touch_debug.log";

void printTouchScreenInfo() {
    // 打印触摸屏信息
    printf("\033[1;31m已调用独家触摸库\033[0m\n");
    printf("Scale factor (touch_s): %f", touch_s);
}

void initializeDownEvent() {
    // 初始化 downEvent 数组
    downEvent[0].type = EV_KEY;
    downEvent[0].code = BTN_TOUCH;
    downEvent[0].value = 1;
    downEvent[1].type = EV_KEY;
    downEvent[1].code = BTN_TOOL_FINGER;
    downEvent[1].value = 1;
}

void Touch_Init(const ImVec2 &s) {
    screenSize = s;
    printTouchScreenInfo();
    initializeDownEvent();



    downEvent[0].type = EV_KEY;
    downEvent[0].code = BTN_TOUCH;
    downEvent[0].value = 1;
    downEvent[1].type = EV_KEY;
    downEvent[1].code = BTN_TOOL_FINGER;
	downEvent[1].value = 1;
    
    char temp[128];
    DIR *dir = opendir("/dev/input/");
    dirent *ptr = NULL;
    int eventCount = 0;
    while ((ptr = readdir(dir)) != NULL)
    {
        if (strstr(ptr->d_name, "event"))
            eventCount++;
    }
    struct input_absinfo abs, absX[maxE], absY[maxE];
    int fd, i, tmp1, tmp2;
    int screenX, screenY, minCnt = eventCount + 1;
    fdNum = 0;
    for (i = 0; i <= eventCount; i++)
    {
        sprintf(temp, "/dev/input/event%d", i);
        fd = open(temp, O_RDWR);
        if (fd)
        {
            uint8_t *bits = NULL;
            ssize_t bits_size = 0;
            int res, j, k;
            bool itmp1 = false, itmp2 = false, itmp3 = false;
            while (1)
            {
                res = ioctl(fd, EVIOCGBIT(EV_ABS, bits_size), bits);
                if (res < bits_size)
                    break;
                bits_size = res + 16;
                bits = (uint8_t *) realloc(bits, bits_size * 2);
                if (bits == NULL)
                {
                    FILE *fpD = fopen(touchDebug, "w+");
                    fprintf(fpD, "获取事件失败\n");
                    fclose(fpD);
                    while (1)
                    {
                        exit(0);
                    }
                }
            }
            for (j = 0; j < res; j++)
            {
                for (k = 0; k < 8; k++)
                    if (bits[j] & 1 << k && ioctl(fd, EVIOCGABS(j * 8 + k), &abs) == 0)
                    {
                        if (j * 8 + k == ABS_MT_SLOT)
                        {
                            itmp1 = true;
                            continue;
                        }
                        if (j * 8 + k == ABS_MT_POSITION_X)
                        {
                            itmp2 = true;
                            continue;
                        }
                        if (j * 8 + k == ABS_MT_POSITION_Y)
                        {
                            itmp3 = true;
                            continue;
                        }
                    }
            }
            if (itmp1 && itmp2 && itmp3)
            {
                tmp1 = ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &absX[fdNum]);
                tmp2 = ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &absY[fdNum]);
                if (tmp1 == 0 && tmp2 == 0)
                {
                    origfd[fdNum] = fd;
                    ioctl(fd, EVIOCGRAB, GRAB);
                    if (i < minCnt)
                    {
                        screenX = absX[fdNum].maximum;
                        screenY = absY[fdNum].maximum;
                        minCnt = i;
                    }
                    fdNum++;
                    if (fdNum >= maxE)
                        break;
                }
            }
            else
            {
                close(fd);
            }
        }
    }
    
    if (minCnt > eventCount)
    {
        FILE *fpD = fopen(touchDebug, "w+");
        fprintf(fpD, "获取屏幕驱动失败\n");
        fclose(fpD);
        while (1)
        {
            exit(0);
        } 
    }

    struct uinput_user_dev ui_dev;
    nowfd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (nowfd <= 0)
    {
        FILE *fpD = fopen(touchDebug, "w+");
        fprintf(fpD, "打开驱动失败\n");
        fclose(fpD);
        while (1)
        {
            exit(0);
        }
    } 

    memset(&ui_dev, 0, sizeof(ui_dev));
    strncpy(ui_dev.name, genRandomString(rand() % 10 + 5), UINPUT_MAX_NAME_SIZE);
    ui_dev.id.bustype = 0;
    ui_dev.id.vendor = rand() % 10 + 5;
    ui_dev.id.product = rand() % 10 + 5;
    ui_dev.id.version = rand() % 10 + 5;

    ioctl(nowfd, UI_SET_PROPBIT, INPUT_PROP_DIRECT);

    ioctl(nowfd, UI_SET_EVBIT, EV_ABS);
    ioctl(nowfd, UI_SET_ABSBIT, ABS_X);
    ioctl(nowfd, UI_SET_ABSBIT, ABS_Y);
    ioctl(nowfd, UI_SET_ABSBIT, ABS_MT_POSITION_X);
    ioctl(nowfd, UI_SET_ABSBIT, ABS_MT_POSITION_Y);
    ioctl(nowfd, UI_SET_ABSBIT, ABS_MT_TRACKING_ID);
    ioctl(nowfd, UI_SET_EVBIT, EV_SYN);
    ioctl(nowfd, UI_SET_EVBIT, EV_KEY);
    ioctl(nowfd, UI_SET_PHYS, genRandomString(rand() % 10 + 5));

    sprintf(temp, "/dev/input/event%d", minCnt);
    fd = open(temp, O_RDWR);
    if (fd)
    {
        struct input_id id;
        if (!ioctl(fd, EVIOCGID, &id))
        {
            ui_dev.id.bustype = id.bustype;
            ui_dev.id.vendor = id.vendor;
            ui_dev.id.product = id.product;
            ui_dev.id.version = id.version;
        }
        uint8_t *bits = NULL;
        ssize_t bits_size = 0;
        int res, j, k;
        while (1)
        {
            res = ioctl(fd, EVIOCGBIT(EV_KEY, bits_size), bits);
            if (res < bits_size)
                break;
            bits_size = res + 16;
            bits = (uint8_t *) realloc(bits, bits_size * 2);
            if (bits == NULL)
            {
                FILE *fpD = fopen(touchDebug, "w+");
                fprintf(fpD, "获取事件失败\n");
                fclose(fpD);
                while (1)
                {
                    exit(0);
                }
            }
        }
        for (j = 0; j < res; j++)
        {
            for (k = 0; k < 8; k++)
                if (bits[j] & 1 << k)
                {
                    if (j * 8 + k == BTN_TOUCH || j * 8 + k == BTN_TOOL_FINGER)
                        continue;
                    ioctl(nowfd, UI_SET_KEYBIT, j * 8 + k);
                }
        } 
    }

    ui_dev.absmin[ABS_MT_POSITION_X] = 0;
    ui_dev.absmax[ABS_MT_POSITION_X] = screenX;
    ui_dev.absmin[ABS_MT_POSITION_Y] = 0;
    ui_dev.absmax[ABS_MT_POSITION_Y] = screenY;

    ui_dev.absmin[ABS_X] = 0;
    ui_dev.absmax[ABS_X] = screenX;
    ui_dev.absmin[ABS_Y] = 0;
    ui_dev.absmax[ABS_Y] = screenY;
    //*retX = screenX;
    //*retY = screenY;

    write(nowfd, &ui_dev, sizeof(ui_dev));

    if (ioctl(nowfd, UI_DEV_CREATE))
    {
        FILE *fpD = fopen(touchDebug, "w+");
        fprintf(fpD, "创建驱动失败\n");
        fclose(fpD);
        while (1)
        {
            exit(0);
        }
    }

    targ tmp[fdNum];
    for (i = 0; i < fdNum; i++)
    {
        tmp[i].fdNum = i;
        tmp[i].S2TX = (float)screenX / (float)absX[i].maximum;
        tmp[i].S2TY = (float)screenY / (float)absY[i].maximum;
        pthread_create(&touchloop, NULL, TypeA, &tmp[i]);
    }
    fdNum++;
    system("chmod 000 -R /proc/bus/input/*");
    system("chmod 311 -R /sys/devices/virtual/input/"); 
    
    touch_screen_size = getTouchScreenDimension(fd);
    touch_s = (touch_screen_size.x + touch_screen_size.y) / (screenSize.x + screenSize.y);
}

void Touch_Down(int id, int x, int y) {
    const int num = fdNum - 1;
    if (num >= 0 && num < maxE && id >= 0 && id < maxF)
    {
        // 边界检查确保数组访问安全
        auto& currentFinger = Finger[num][id];
        
        // 设置手指的唯一标识
        currentFinger.id = (num * 2 + 1) * maxF + id;
        
        // 检查缩放系数是否有效，避免除以零错误
        if (touch_s != 0) {
            // 将触摸坐标乘以缩放系数
            currentFinger.x = x * touch_s;
            currentFinger.y = y * touch_s;
        } else {
            // 缩放系数无效，记录日志或进行错误处理
            // 这里只是简单输出错误信息到控制台
     //       std::cerr << "Error: Invalid touch_s value. Division by zero avoided." << std::endl;
        }
        
        // 设置手指大小参数
        currentFinger.size1 = currentFinger.size2 = currentFinger.size3 = 8;
        
        // 标记手指按下状态，并上传触摸事件
        currentFinger.isDown = true;
        Upload();
    }
    else
    {
        // 手指索引或 ID 超出有效范围，记录日志或进行错误处理
        // 这里只是简单输出错误信息到控制台
     ///   std::cerr << "Error: Invalid finger index or ID." << std::endl;
    }
}


void Touch_Move(int id, int x, int y) {
    int num = fdNum - 1;
    if (num >= 0 && num < maxE && id >= 0 && id < maxF) {
        // 设置手指的唯一标识和触摸坐标，进行有效性检查
        Finger[num][id].id = (num * 2 + 1) * maxF + id;
        Finger[num][id].x = x * touch_s;
        Finger[num][id].y = y * touch_s;
        Finger[num][id].size1 = 8;
        Finger[num][id].size2 = 8;
        Finger[num][id].size3 = 8;
        Finger[num][id].isDown = true;
        // 打印缩放因子   
        Upload();
    }
    else
    {
        // 手指索引或 ID 超出有效范围，记录日志或进行错误处理
        // 这里只是简单输出错误信息到控制台
   //     std::cerr << "Error: Invalid finger index or ID." << std::endl;
    }
}


void Touch_Up(int id) {
    usleep(3 * 1000); // 延时 3 毫秒
    int num = fdNum - 1;
    if (num >= 0 && num < maxE && id >= 0 && id < maxF) {
        // 标记手指抬起状态，并上传触摸事件
        Finger[num][id].isDown = false;
        Finger[num][id].isUp = true;
        Upload();
    } else {
        // 手指索引或 ID 超出有效范围，记录日志或进行错误处理
        // 这里只是简单输出错误信息到控制台
        // std::cerr << "Error: Invalid finger index or ID." << std::endl;
    }
}


void Touch_setOrientation(int orientation_) {
    ::Touch_orientation = orientation_;
}
