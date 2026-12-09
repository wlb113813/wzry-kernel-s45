#pragma once
#include <string.h>
#include <chrono>

// 野怪倒计时器 (纯本地计时, 无内存写、无进程注入)
#define MAX_MONSTERS 25

static int monsterTimerCD[MAX_MONSTERS] = {0};
static std::chrono::steady_clock::time_point monsterDeathClock[MAX_MONSTERS] = {};
static int monsterDeathRespawnSec[MAX_MONSTERS] = {0};
static bool monsterTimerActive[MAX_MONSTERS] = {false};
static int monsterPrevHP[MAX_MONSTERS] = {0};
static int monsterCacheID[MAX_MONSTERS] = {0};
static float monsterCacheMapX[MAX_MONSTERS] = {0};
static float monsterCacheMapY[MAX_MONSTERS] = {0};

inline int getMonsterRespawnTime(int monsterId) {
    switch (monsterId) {
        case 266010: case 266011:
            return 90;
        case 16411:
            return 60;
        case 266050: case 266023: case 266008:
        case 266060: case 266052: case 266054:
        case 266051: case 2660142: case 266061:
        case 266053: case 2660541:
            return 70;
        default:
            return 0;
    }
}

static void resetMonsterTimers() {
    memset(monsterTimerCD, 0, sizeof(monsterTimerCD));
    memset(monsterDeathRespawnSec, 0, sizeof(monsterDeathRespawnSec));
    memset(monsterTimerActive, 0, sizeof(monsterTimerActive));
    memset(monsterPrevHP, 0, sizeof(monsterPrevHP));
    memset(monsterCacheID, 0, sizeof(monsterCacheID));
    memset(monsterCacheMapX, 0, sizeof(monsterCacheMapX));
    memset(monsterCacheMapY, 0, sizeof(monsterCacheMapY));
}

static void updateMonsterTimer(int idx, int currentHP, int monsterId) {
    if (idx < 0 || idx >= MAX_MONSTERS) return;

    auto nowClock = std::chrono::steady_clock::now();
    monsterCacheID[idx] = monsterId;

    int prevHp = monsterPrevHP[idx];

    if (prevHp > 0 && currentHP <= 0 && monsterId > 0) {
        int respawnSec = getMonsterRespawnTime(monsterId);
        if (respawnSec > 0) {
            monsterDeathClock[idx] = nowClock;
            monsterDeathRespawnSec[idx] = respawnSec;
            monsterTimerActive[idx] = true;
        }
    }

    if (monsterTimerActive[idx]) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            nowClock - monsterDeathClock[idx]).count();
        int remaining = monsterDeathRespawnSec[idx] - (int)elapsed;
        monsterTimerCD[idx] = (remaining > 0) ? remaining : 0;
        if (monsterTimerCD[idx] <= 0) {
            monsterTimerActive[idx] = false;
            monsterDeathRespawnSec[idx] = 0;
        }
    }

    monsterPrevHP[idx] = currentHP;
}

static void initMonsterTimersOnStart(int, int[], int[]) {
}
