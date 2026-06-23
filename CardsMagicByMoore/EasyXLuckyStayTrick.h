#pragma once
#include "LuckyStayTrick.h"
#include "EasyXGameScreen.h"

class EasyXLuckyStayTrick : public LuckyStayTrick {
public:
    EasyXLuckyStayTrick();
    void run() override;

private:
    // draw card row centered (always at middle of card area)
    void drawCenteredRow(const std::vector<Card<Suit, Rank>>& cards, int startY);
    // animated: move first card to end (n times)
    void animateRotateLeft(int times, const wchar_t* label, int delayMs = 60);
    // animated: remove first card (fly away)
    void animateRemoveFirst(const wchar_t* label, int delayMs = 80);
    // animated: insert first n cards after position m
    void animateInsertAfter(int n, int m, int delayMs = 60);
    // animated: show tearing (4 -> 8)
    void animateTear(int delayMs = 80);
    // get vector from deck
    std::vector<Card<Suit, Rank>> deckToVector();
    // pause
    bool checkPauseClick();
    bool handlePauseEasyX();
    // wait for click
    static void waitClick();
};
