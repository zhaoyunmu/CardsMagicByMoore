#pragma once
#include "MagicTrick.h"
#include "Deck.h"
#include "Card.h"

class LuckyStayTrick : public MagicTrick {
protected:
    static const int N = 8;

    Deck<Card<Suit, Rank>> deck;
    Deck<Card<Suit, Rank>> half;
    Card<Suit, Rank> hiddenCard;
    int currentStep;      // 0 = 未开始，1-7 = 已完成对应步骤
    bool hasHiddenCard;   // 标记第4步是否设置了隐藏卡牌

    void initTrick();

    // 各步骤实现函数
    void step2_nameLength();
    void step3_insertThree();
    void step4_hideCard();
    void step5_gender();
    void step6_belucky();
    void step7_goodLuck();

public:
    LuckyStayTrick();

    void run() override;
    void performRound() override {}  // 未使用 — run 函数已完整重写流程
    void revealCard() override;      // 对比隐藏卡牌与最后一张牌

    std::string getTrickType() const override { return "Lucky_Stay_Trick"; }
    bool saveGame(GameState& state) const override;
    bool loadGame(const GameState& state) override;
};