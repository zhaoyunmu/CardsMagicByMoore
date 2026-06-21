#pragma once
#include "ClassicCardTrick.h"
#include "EasyXGameScreen.h"

class EasyXClassicTrick : public ClassicCardTrick {
public:
    EasyXClassicTrick(int n, int target, int pileSize, const std::string& type);
    void performRound();
    void revealCard();
    void run();
private:
    bool handlePauseEasyX();
    bool checkPauseClick();
};
