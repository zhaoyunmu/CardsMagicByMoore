#pragma once
#include "LuckyStayTrick.h"
#include "EasyXGameScreen.h"

class EasyXLuckyStayTrick : public LuckyStayTrick {
public:
    EasyXLuckyStayTrick();
    void run() override;

private:
    std::vector<Card<Suit, Rank>> m_originalDeck;
    bool m_hiddenIsTop = true;
    void initHalfTracking();
    bool isTopHalf(int deckIdx);
    void drawRow(const std::vector<Card<Suit, Rank>>& cards, int startY); // uses isTopHalf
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
