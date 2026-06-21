#pragma once

#include "Deck.h"
#include "Card.h"
#include "GameState.h"
#include <string>
#include <iostream>

// 暂停菜单返回动作枚举（handlePause 共用）
enum PauseAction {
    PAUSE_RESUME = 0,    // 继续游戏
    PAUSE_SAVE_CONT,     // 保存至status.dat并继续游玩
    PAUSE_SAVE_EXIT,     // 保存存档并返回主菜单
    PAUSE_EXIT_NOSAVE,   // 放弃存档直接返回主菜单
    PAUSE_RESTART        // 重新开始当前魔术
};

// 所有魔术的抽象基类
// 子类必须实现 performRound()、revealCard()、getTrickType()
// 若需要完全自定义流程，可重写 run() 方法
class MagicTrick {
protected:
    int deckSize;           // 当前魔术使用的卡牌总数
    int rounds;             // 发牌轮数（经典魔术为3轮，幸运停留为1轮）
    int score;              // 累计得分（猜对+10分，猜错-5分）
    int playCount;          // 本次会话游玩次数
    int shuffleCount;       // 牌堆洗牌总次数
    int deckState;          // 0 = 已收牌合并，1 = 已分开发牌
    int streak;             // 连续猜对次数
    bool exitRequested;     // 暂停菜单触发标记：玩家请求退出
    bool restartRequested;  // 暂停菜单触发标记：玩家请求重开
    bool saveRequested;     // 为true代表保存并退出，false代表不保存直接退出
    std::string playerName;

public:
    MagicTrick(int size = 21, int r = 3)
        : deckSize(size), rounds(r), score(0), playCount(0),
        shuffleCount(0), deckState(0), streak(0), exitRequested(false),
        restartRequested(false), saveRequested(false), playerName("Player") {
    }

    virtual ~MagicTrick() = default;

    // ---- 必须被子类重写的纯虚函数 ----
    virtual void performRound() = 0;
    virtual void revealCard() = 0;
    virtual std::string getTrickType() const = 0;

    // 主运行循环（可完全重写，例如幸运停留、我是魔术师魔术）
    virtual void run();

    // ---- 分数/数据获取接口 ----
    int getScore() const { return score; }
    int getPlayCount() const { return playCount; }
    int getStreak() const { return streak; }
    void setScore(int s) { score = s; }
    void setPlayCount(int p) { playCount = p; }
    void setStreak(int s) { streak = s; }

    void setPlayerName(const std::string& name) { playerName = name; }
    const std::string& getPlayerName() const { return playerName; }

    // ---- 存档、读档相关 ----
    virtual bool saveGame(GameState& state) const;
    virtual bool loadGame(const GameState& state);
    bool saveGameToFile();          // 快捷接口：保存到status.dat

    // ---- 全局共用暂停菜单 ----
    PauseAction handlePause();

    // ---- 状态标记判断 ----
    bool isRestartRequested() const { return restartRequested; }
    void clearRestartFlag() { restartRequested = false; }
    bool isExitRequested() const { return exitRequested; }
    bool isSaveRequested() const { return saveRequested; }
};