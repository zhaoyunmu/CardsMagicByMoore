#pragma once
#include "LuckyStayTrick.h"
#include "EasyXGameScreen.h"

class EasyXLuckyStayTrick : public LuckyStayTrick {
public:
    EasyXLuckyStayTrick();
    void run() override;

private:
    bool m_isTopHalf[8];
    bool m_hiddenIsTop = true; // whether the hidden card is a top-half
    void initHalfTracking();
    void rotateHalfTracking();
    void removeFirstHalfTracking();
    void insertAfterHalfTracking(int n, int m);

    std::vector<Card<Suit, Rank>> deckToVector();
    void drawHalfCardRow(const std::vector<Card<Suit, Rank>>& cards, int startY);
    void animateRotateLeft(int times, int delayMs = 60);
    void animateRemoveFirst(const wchar_t* label, int delayMs = 80);
    void animateTear(int delayMs = 80);

    bool checkPauseClick();
    bool handlePauseEasyX();
    static void waitClick();
};
