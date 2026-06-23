#pragma once
#include <vector>
#include "LuckyStayTrick.h"
#include "EasyXGameScreen.h"

class EasyXLuckyStayTrick : public LuckyStayTrick {
public:
    EasyXLuckyStayTrick();
    void run() override;
    bool saveGame(GameState& state) const override;
    bool loadGame(const GameState& state) override;

private:
    bool m_isTop[8]; // track top-half status for cards 0..size-1
    bool m_hiddenWasTop = true; // track hidden card's half
    void syncTop();  // recalculate m_isTop from current deck
    void drawRow(const std::vector<Card<Suit, Rank>>& cards, int startY);

    std::vector<Card<Suit, Rank>> deckToVector();
    void animateRotateLeft(int times, int delayMs = 60);
    void animateRemoveFirst(const wchar_t* label = NULL, int delayMs = 80);
    void animateTear(int delayMs = 80);
    void drawHalfAt(int x, int y, int w, int h, const Card<Suit, Rank>& card, bool isTop, bool forceShow = false);

    bool checkPauseClick();
    bool handlePauseEasyX();
    static void waitClick();
};
