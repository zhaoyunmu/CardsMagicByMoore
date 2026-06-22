#include "EasyXClassicTrick.h"
#include "EasyXUI.h"
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

// ---- card sound helper ----
static void playCardSound() {
    static bool opened = false;
    if (!opened) {
        mciSendString(L"open \"card_slap.mp3\" type mpegvideo alias slap", NULL, 0, NULL);
        opened = true;
    }
    mciSendString(L"seek slap to start", NULL, 0, NULL);
    mciSendString(L"play slap", NULL, 0, NULL);
}
static void closeCardSound() {
    mciSendString(L"close slap", NULL, 0, NULL);
}

EasyXClassicTrick::EasyXClassicTrick(int n, int target, int pileSize, const std::string& type)
    : ClassicCardTrick(n, target, pileSize, type) {}

// get hovered pile (1/2/3) from mouse position
static int getHoveredPile(const ExMessage* msg) {
    auto cardR = EasyXGameScreen::getCardArea();
    int pileW = (WINDOW_WIDTH - 80) / 3;
    int sx = 20;
    for (int i = 0; i < 3; ++i) {
        int px = sx + i * pileW;
        if (msg->x >= px && msg->x <= px + pileW && msg->y >= cardR.y && msg->y <= cardR.y + cardR.h)
            return i + 1;
    }
    return -1;
}

// ---- 3-pile display + mouse selection ----
void EasyXClassicTrick::performRound() {
    deckState = 1;
    dealCards();

    // build final pile vectors for later use
    std::vector<Card<Suit, Rank>> finalPiles[3];
    for (int i = 0; i < pile1.getSize(); ++i) finalPiles[0].push_back(pile1.getCard(i));
    for (int i = 0; i < pile2.getSize(); ++i) finalPiles[1].push_back(pile2.getCard(i));
    for (int i = 0; i < pile3.getSize(); ++i) finalPiles[2].push_back(pile3.getCard(i));

    int totalCards = pile1.getSize() + pile2.getSize() + pile3.getSize();
    int startY = EasyXGameScreen::getCardArea().y + (EasyXGameScreen::getCardArea().h - 220) / 2;

    // ---- DEALING ANIMATION: cycle 1-2-3 with 80ms per card ----
    std::vector<Card<Suit, Rank>> animPiles[3];
    for (int step = 0; step < totalCards; ++step) {
        int pi = step % 3;
        Card<Suit, Rank> card = deck.getCard(step);
        animPiles[pi].push_back(card);
        playCardSound();

        EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawThreePiles(animPiles[0], animPiles[1], animPiles[2], startY);
        EasyXGameScreen::drawStatusBar(
            std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
        EasyXGameScreen::drawPanel(L"Dealing cards...");
        FlushBatchDraw();
        Sleep(80);
    }
    // animation done, use finalPiles for selection
    closeCardSound();
    std::vector<Card<Suit, Rank>>* piles = finalPiles;

    int chosen = 0;
    ExMessage msg;

    while (chosen == 0) {
        int hoveredPile = -1;
        bool pauseClicked = false;
        while (peekmessage(&msg, EM_MOUSE)) {
            if (msg.message == WM_MOUSEMOVE) {
                hoveredPile = getHoveredPile(&msg);
            }
            if (msg.message == WM_LBUTTONDOWN) {
                int barClick = EasyXGameScreen::handleStatusBarClick(msg);
                if (barClick == 1) {
                    pauseClicked = true;
                } else if (barClick == 2) {
                    EasyXGameScreen::toggleHideCards();
                } else {
                    int p = getHoveredPile(&msg);
                    if (p > 0) chosen = p;
                }
            }
        }

        if (pauseClicked) {
            const wchar_t* btns[] = { L"Resume", L"Restart", L"Save & Exit", L"Exit (No Save)" };
            int c = EasyXGameScreen::waitForButtonChoice(L"PAUSED", btns, 4);
            if (c == 1) { restartRequested = true; return; }
            if (c == 2) { saveRequested = true; exitRequested = true; return; }
            if (c == 3) { exitRequested = true; return; }
        }

        // ALSO check cursor position every frame (even without mouse move events)
        {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(GetHWnd(), &pt);
            ExMessage curMsg;
            curMsg.x = pt.x;
            curMsg.y = pt.y;
            int curPile = getHoveredPile(&curMsg);
            if (curPile > 0) hoveredPile = curPile;
        }

        // draw
        EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawThreePiles(piles[0], piles[1], piles[2], startY);
        EasyXGameScreen::drawStatusBar(
            std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);

        // show BIG preview only for hovered pile
        if (hoveredPile > 0) {
            int pi = hoveredPile - 1;
            int previewY = EasyXGameScreen::getPanelArea().y + 15;
            int nCards = (int)piles[pi].size();
            int bigW = EasyXGameScreen::CARD_W;
            int bigH = EasyXGameScreen::CARD_H;
            int totalW = nCards * (bigW + 6) - 6;
            int startX = (WINDOW_WIDTH - totalW) / 2;
            if (startX < 10) startX = 10;
            for (int k = 0; k < nCards; ++k) {
                wchar_t s[4], r[4];
                bool red;
                EasyXGameScreen::cardToDisplay(piles[pi][k], s, r, red);
                EasyXCardPainter::drawCard(startX + k * (bigW + 6), previewY,
                    bigW, bigH, s, r, red);
            }
            wchar_t lbl[64];
            swprintf_s(lbl, 64, L"Pile %d (%d cards) - click to select", hoveredPile, nCards);
            setbkmode(TRANSPARENT);
            settextcolor(RGB(220, 190, 60));
            settextstyle(16, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
            outtextxy(20, previewY + bigH + 5, lbl);
        }
        else {
            EasyXGameScreen::drawPanel(L"Point to a pile, then click to select");
        }

        FlushBatchDraw();
        Sleep(16);
    }

    gatherPiles(chosen);
    deckState = 0;
}

// ---- reveal magician's guess ----
void EasyXClassicTrick::revealCard() {
    Card<Suit, Rank> guessed = deck.getCard(TARGET);

    EasyXGameScreen::drawTableBackground();
    EasyXGameScreen::drawStatusBar(
        std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);

    int bigW = 100, bigH = 140;
    int cx = (WINDOW_WIDTH - bigW) / 2;
    int cy = EasyXGameScreen::getCardArea().y + 40;
    wchar_t suitStr[4], rankStr[4];
    bool isRed;
    EasyXGameScreen::cardToDisplay(guessed, suitStr, rankStr, isRed);
    EasyXCardPainter::drawCard(cx, cy, bigW, bigH, suitStr, rankStr, isRed);

    setlinecolor(RGB(220, 190, 60));
    setlinestyle(PS_SOLID, 3);
    roundrect(cx - 4, cy - 4, cx + bigW + 4, cy + bigH + 4, 10, 10);

    setbkmode(TRANSPARENT);
    settextcolor(TEXT_GOLD);
    settextstyle(24, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
    wchar_t revealMsg[64];
    swprintf_s(revealMsg, L"Magician guesses: %s %s", suitStr, rankStr);
    outtextxy(40, cy + bigH + 30, revealMsg);

    EasyXGameScreen::drawPanel(L"Click anywhere to continue...");
    FlushBatchDraw();

    ExMessage msg;
    while (true) { while (peekmessage(&msg, EM_MOUSE)) if (msg.message == WM_LBUTTONDOWN) return; Sleep(16); }
}

// ---- full game flow ----
void EasyXClassicTrick::run() {
    // clean up stale save from other players/tricks
    GameState cleanupSt;
    if (cleanupSt.loadStatus() && (cleanupSt.playerName != playerName || cleanupSt.trickType != getTrickType())) {
        std::remove("status.dat");
    }

    // if loaded from save (currentRound > 0), skip initial display
    bool isResume = (currentRound > 0);
    bool playing = true;

    while (playing) {
        if (!isResume) {
            playCount++;
            deckState = 0;
            if (deck.getSize() != N) initDeck();

            // --- show all cards, wait to start ---
            std::vector<Card<Suit, Rank>> allCards;
            for (int i = 0; i < deck.getSize(); ++i)
                allCards.push_back(deck.getCard(i));

            int cols = (N <= 15) ? 5 : 7;
            bool waiting = true;
            ExMessage msg;
            while (waiting) {
                while (peekmessage(&msg, EM_MOUSE)) {
                    if (msg.message == WM_LBUTTONDOWN) {
                        int barClick = EasyXGameScreen::handleStatusBarClick(msg);
                        if (barClick == 1) {
                            const wchar_t* btns[] = { L"Resume", L"Restart", L"Save & Exit", L"Exit (No Save)" };
                            int c = EasyXGameScreen::waitForButtonChoice(L"PAUSED", btns, 4);
                            if (c == 1) { restartRequested = true; waiting = false; break; }
                            if (c >= 2) { exitRequested = true; saveRequested = (c == 2); playing = false; waiting = false; break; }
                        } else if (barClick == 2) {
                            EasyXGameScreen::toggleHideCards();
                        } else {
                            waiting = false;
                        }
                    }
                }
                if (!waiting) break;
                EasyXGameScreen::drawTableBackground();
                EasyXGameScreen::drawStatusBar(
                    std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                int startY = EasyXGameScreen::getCardArea().y + 20;
                EasyXGameScreen::drawCardGrid(allCards, cols, startY);
                wchar_t buf[128];
                swprintf_s(buf, L"Memorize one of these %d cards, then click anywhere to start", N);
                EasyXGameScreen::drawPanel(buf);
                FlushBatchDraw();
                Sleep(16);
            }
            if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
            if (restartRequested) { restartRequested = false; initDeck(); continue; }
        }
        isResume = false;

        // 3 rounds of pile selection
        for (int r = (currentRound > 0 ? currentRound : 1); r <= rounds; ++r) {
            currentRound = r;
            performRound();
            if (exitRequested) { if (saveRequested) saveGameToFile(); playing = false; break; }
            if (restartRequested) { restartRequested = false; initDeck(); currentRound = 0; break; }
        }
        if (!playing) break;
        if (currentRound == 0) continue;

        // reveal
        revealCard();

        // player clicks their card
        std::vector<Card<Suit, Rank>> allCards2;
        for (int i = 0; i < deck.getSize(); ++i)
            allCards2.push_back(deck.getCard(i));

        int cols = (N <= 15) ? 5 : 7;
        int pick = -1;
        ExMessage msg;
        while (pick < 0) {
            while (peekmessage(&msg, EM_MOUSE)) {
                if (msg.message == WM_LBUTTONDOWN) {
                    int barClick = EasyXGameScreen::handleStatusBarClick(msg);
                    if (barClick == 1) {
                        const wchar_t* btns[] = { L"Resume", L"Restart", L"Save & Exit", L"Exit (No Save)" };
                        int c = EasyXGameScreen::waitForButtonChoice(L"PAUSED", btns, 4);
                        if (c == 1) { restartRequested = true; pick = N; break; }
                        if (c >= 2) { exitRequested = true; saveRequested = (c == 2); playing = false; pick = N; break; }
                    } else if (barClick == 2) {
                        EasyXGameScreen::toggleHideCards();
                    } else {
                        int startY = EasyXGameScreen::getCardArea().y + 10;
                        int gapX = 8, gapY = 8;
                        int totalW2 = cols * (EasyXGameScreen::CARD_W + gapX) - gapX;
                        int startX2 = (WINDOW_WIDTH - totalW2) / 2;
                        if (startX2 < 10) startX2 = 10;
                        for (int i = 0; i < N; ++i) {
                            int row = i / cols, col = i % cols;
                            int cx = startX2 + col * (EasyXGameScreen::CARD_W + gapX);
                            int cy = startY + row * (EasyXGameScreen::CARD_H + gapY + 16);
                            if (msg.x >= cx && msg.x <= cx + EasyXGameScreen::CARD_W && msg.y >= cy && msg.y <= cy + EasyXGameScreen::CARD_H) {
                                pick = i;
                                break;
                            }
                        }
                    }
                }
            }
            if (pick >= 0) break;
            if (restartRequested || exitRequested) break;
            EasyXGameScreen::drawTableBackground();
            EasyXGameScreen::drawStatusBar(
                std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
            EasyXGameScreen::drawCardGrid(allCards2, cols,
                EasyXGameScreen::getCardArea().y + 10);
            wchar_t buf[64];
            swprintf_s(buf, L"Click the card you remembered (1-%d)", N);
            EasyXGameScreen::drawPanel(buf);
            FlushBatchDraw();
            Sleep(16);
        }
        if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
        if (restartRequested) { restartRequested = false; initDeck(); continue; }

        // scoring
        bool correct = (allCards2[pick] == deck.getCard(TARGET));
        if (correct) { streak++; score += 10; }
        else { streak = 0; score -= 5; }

        // show result
        {
            EasyXGameScreen::drawTableBackground();
            EasyXGameScreen::drawStatusBar(
                std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
            setbkmode(TRANSPARENT);
            if (correct) {
                settextcolor(RGB(100, 220, 100));
                settextstyle(36, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
                wchar_t res[64];
                swprintf_s(res, L"CORRECT! +10 (Score: %d, Streak: %d)", score, streak);
                outtextxy(40, 250, res);
            } else {
                settextcolor(RGB(220, 80, 80));
                settextstyle(36, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
                wchar_t res[64];
                swprintf_s(res, L"WRONG! -5 (Score: %d)", score);
                outtextxy(40, 250, res);
            }
            EasyXGameScreen::drawPanel(L"Click to continue...");
            FlushBatchDraw();
            ExMessage m;
            while (true) { peekmessage(&m, EM_MOUSE); if (m.message == WM_LBUTTONDOWN) break; Sleep(16); }
        }

        // replay / exit
        const wchar_t* replayBtns[] = { L"Play Again", L"Exit" };
        int replayChoice = EasyXGameScreen::waitForButtonChoice(
            correct ? L"Great! Play again?" : L"Don't give up! Play again?", replayBtns, 2);
        if (replayChoice == 1) playing = false;
        else { initDeck(); currentRound = 0; }
    }
}
