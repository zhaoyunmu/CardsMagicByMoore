#pragma once
#include "MagicTrick.h"
#include "Deck.h"
#include "Card.h"

// 15/21/27张牌魔术统一基类 — 三种魔术逻辑完全一致，
// 仅牌堆大小、目标卡牌位置、单叠牌数量存在区别。
class ClassicCardTrick : public MagicTrick {
protected:
    int N;//总数15 21 27
    int TARGET;//目标牌位置8 11 14
    int PILE_SIZE;//5 7 9
    std::string trickType;

    Deck<Card<Suit, Rank>> deck;
    Deck<Card<Suit, Rank>> pile1, pile2, pile3;
    int currentRound;

    void initDeck();//洗牌发牌
    void dealCards();//分三叠
    void gatherPiles(int chosen);//合拢

public:
    ClassicCardTrick(int n, int target, int pileSize, const std::string& type);

    void performRound() override;
    void revealCard() override;
    void run() override;

    std::string getTrickType() const override { return trickType; }
    bool saveGame(GameState& state) const override;
    bool loadGame(const GameState& state) override;
};