#pragma once
#include "IMMagician.h"
#include "EasyXGameScreen.h"

class EasyXIMMagician : public IMMagician {
public:
    EasyXIMMagician();
    void run() override;
private:
    // single round: deal 3 piles, player clicks order, merge
    bool doRoundEasyX(int roundNum, bool skipMerge = false);
    // reveal: show initial deck, player clicks their guess
    void revealCardEasyX();
    // pause handling
    bool checkPauseClick();
    bool handlePauseEasyX(int elapsedSec);
};
