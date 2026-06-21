#include "EasyXClassicTrick.h"
#include "EasyXUI.h"

EasyXClassicTrick::EasyXClassicTrick(int n, int target, int pileSize, const std::string& type)
    : ClassicCardTrick(n, target, pileSize, type) {}

bool EasyXClassicTrick::checkPauseClick() {
    ExMessage msg;
    while (peekmessage(&msg, EM_MOUSE)) {
        if (msg.message == WM_LBUTTONDOWN && EasyXGameScreen::handleStatusBarClick(msg))
            return true;
    }
    return false;
}

bool EasyXClassicTrick::handlePauseEasyX() {
    const wchar_t* btns[] = { L"Resume", L"Restart", L"Save & Exit", L"Exit (No Save)" };
    int choice = EasyXGameScreen::waitForButtonChoice(L"PAUSED", btns, 4);
    switch (choice) {
    case 0: return false;
    case 1: restartRequested = true; return true;
    case 2: saveRequested = true; exitRequested = true; return true;
    case 3: exitRequested = true; return true;
    }
    return false;
}

void EasyXClassicTrick::performRound() {
    deckState = 1;
    dealCards();
    std::vector<Card<Suit, Rank>> v1, v2, v3;
    for (int i = 0; i < pile1.getSize(); ++i) v1.push_back(pile1.getCard(i));
    for (int i = 0; i < pile2.getSize(); ++i) v2.push_back(pile2.getCard(i));
    for (int i = 0; i < pile3.getSize(); ++i) v3.push_back(pile3.getCard(i));
    int startY = EasyXGameScreen::getCardArea().y + 10;
    bool chosen = false;
    while (!chosen) {
        EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawThreePiles(v1, v2, v3, startY);
        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
        EasyXGameScreen::drawPanel(L"Click the pile with your card");
        if (checkPauseClick()) { if (handlePauseEasyX()) return; }
        ExMessage msg;
        while (peekmessage(&msg, EM_MOUSE)) {
            if (msg.message == WM_LBUTTONDOWN) {
                auto cardR = EasyXGameScreen::getCardArea();
                int pileW = (WINDOW_WIDTH - 80) / 3;
                int sx = 20;
                for (int i = 0; i < 3; ++i) {
                    int px = sx + i * pileW;
                    if (msg.x >= px && msg.x <= px + pileW && msg.y >= cardR.y && msg.y <= cardR.y + cardR.h) {
                        gatherPiles(i + 1);
                        chosen = true;
                        break;
                    }
                }
            }
        }
        FlushBatchDraw();
        Sleep(16);
    }
    deckState = 0;
}

void EasyXClassicTrick::revealCard() {
    Card<Suit, Rank> guessed = deck.getCard(TARGET);
    EasyXGameScreen::drawTableBackground();
    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
    int bigW = 100, bigH = 140;
    int cx = (WINDOW_WIDTH - bigW) / 2;
    int cy = EasyXGameScreen::getCardArea().y + 30;
    wchar_t suitStr[4], rankStr[4];
    bool isRed;
    EasyXGameScreen::cardToDisplay(guessed, suitStr, rankStr, isRed);
    EasyXCardPainter::drawCard(cx, cy, bigW, bigH, suitStr, rankStr, isRed);
    setlinecolor(RGB(220, 190, 60));
    setlinestyle(PS_SOLID, 3);
    roundrect(cx - 3, cy - 3, cx + bigW + 3, cy + bigH + 3, 8, 8);
    setbkmode(TRANSPARENT);
    settextcolor(TEXT_GOLD);
    settextstyle(22, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
    wchar_t revealMsg[64];
    swprintf_s(revealMsg, L"Magician guesses: %s %s", suitStr, rankStr);
    outtextxy(40, cy + bigH + 20, revealMsg);
    EasyXGameScreen::drawPanel(L"Click anywhere...");
    FlushBatchDraw();
    ExMessage msg;
    while (true) { while (peekmessage(&msg, EM_MOUSE)) if (msg.message == WM_LBUTTONDOWN) return; Sleep(16); }
}

void EasyXClassicTrick::run() {
    bool playing = true;
    while (playing) {
        playCount++;
        deckState = 0;
        if (deck.getSize() != N) initDeck();
        currentRound = 0;
        for (int r = 1; r <= rounds; ++r) {
            currentRound = r;
            performRound();
            if (exitRequested) { playing = false; break; }
            if (restartRequested) { restartRequested = false; initDeck(); currentRound = 0; break; }
        }
        if (!playing) break;
        if (currentRound == 0) continue;
        revealCard();
        const wchar_t* replayBtns[] = { L"Play Again", L"Exit" };
        int replayChoice = EasyXGameScreen::waitForButtonChoice(L"Play again?", replayBtns, 2);
        if (replayChoice == 1) playing = false;
        else { initDeck(); currentRound = 0; }
    }
}
