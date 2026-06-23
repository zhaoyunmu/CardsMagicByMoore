#pragma once
#include "MagicTrick.h"
#include "Deck.h"
#include "Card.h"
#include <ctime>

class IMMagician : public MagicTrick {
protected:
    static const int N = 21;

    Deck<Card<Suit, Rank>> deck;
    Deck<Card<Suit, Rank>> initialDeck;  // 原始21张牌的快照
    Card<Suit, Rank> chosenCard;         // 程序随机选定的目标牌
    int currentStep;                     // 0 = 未开始，1-3 = 已完成对应轮次
    std::time_t startTime;
    int pauseElapsed;                    // 进入暂停时已消耗时长（-1 = 未暂停）
    int elapsedSeconds;                  // 从开局到猜对用时（-1 = 无记录）
    bool guessedCorrectly;               // 玩家最终猜测是否正确

    void initDeck();

    // 按照公式合并三叠牌：
    //   i = 观众指定牌叠，j = i+1（循环取模），k = i+2（循环取模）
    //   选择1（放顶部） -> piles[i] + piles[j] + piles[k]
    //   选择2（放中间） -> piles[j] + piles[i] + piles[k]
    //   选择3（放底部） -> piles[j] + piles[k] + piles[i]
    void mergePiles(Deck<Card<Suit, Rank>> piles[3], int audiencePile, int playerChoice);

    // 单轮流程：发牌 → 确认目标牌叠 → 询问玩家 → 合并牌堆。退出/重开时返回false。
    bool doRound(int roundNum, bool skipMerge = false);

public:
    IMMagician();

    void run() override;
    void performRound() override {}
    void revealCard() override;

    std::string getTrickType() const override { return "Magician_Trick"; }
    bool saveGame(GameState& state) const override;
    bool loadGame(const GameState& state) override;

    int getElapsedSeconds() const { return elapsedSeconds; }
    bool wasGuessCorrect() const { return guessedCorrectly; }
};