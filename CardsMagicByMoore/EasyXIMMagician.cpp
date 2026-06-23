#include "EasyXIMMagician.h"
#include "EasyXUI.h"
#include <ctime>

EasyXIMMagician::EasyXIMMagician() : IMMagician() {}

// ---- helpers ----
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

bool EasyXIMMagician::checkPauseClick() {
    ExMessage msg;
    while (peekmessage(&msg, EM_MOUSE)) {
        int bar = EasyXGameScreen::handleStatusBarClick(msg);
        if (bar == 1) return true;
        if (bar == 2) EasyXGameScreen::toggleHideCards();
    }
    return false;
}

bool EasyXIMMagician::handlePauseEasyX(int elapsedSec) {
    time_t pauseStart = std::time(nullptr);
    const wchar_t* btns[] = { L"Resume", L"Restart", L"Save & Exit", L"Exit (No Save)" };
    int c = EasyXGameScreen::waitForButtonChoice(L"PAUSED", btns, 4);
    time_t pauseEnd = std::time(nullptr);
    if (c == 0) { // resume -> adjust startTime to freeze timer during pause
        startTime += (pauseEnd - pauseStart);
        return false;
    }
    if (c == 1) { restartRequested = true; return true; }
    if (c == 2) {
        pauseElapsed = elapsedSec;
        saveRequested = true; exitRequested = true; return true;
    }
    if (c == 3) { exitRequested = true; return true; }
    return false;
}

// ---- single round ----
bool EasyXIMMagician::doRoundEasyX(int roundNum, bool skipMerge) {
    // deal into 3 piles
    Deck<Card<Suit, Rank>> pile1(N / 3), pile2(N / 3), pile3(N / 3);
    deck.splitIntoThreePiles(pile1, pile2, pile3);
    Deck<Card<Suit, Rank>> piles[3] = { pile1, pile2, pile3 };

    // build vectors for display
    std::vector<Card<Suit, Rank>> v[3];
    for (int i = 0; i < pile1.getSize(); ++i) v[0].push_back(pile1.getCard(i));
    for (int i = 0; i < pile2.getSize(); ++i) v[1].push_back(pile2.getCard(i));
    for (int i = 0; i < pile3.getSize(); ++i) v[2].push_back(pile3.getCard(i));

    // find which pile has the chosen card
    int audiencePile = 0;
    for (int p = 0; p < 3; ++p)
        for (int c = 0; c < piles[p].getSize(); ++c)
            if (piles[p].getCard(c) == chosenCard) { audiencePile = p + 1; break; }

    // dealing animation
    int totalCards = pile1.getSize() + pile2.getSize() + pile3.getSize();
    int startY = EasyXGameScreen::getCardArea().y + (EasyXGameScreen::getCardArea().h - 220) / 2;

    std::vector<Card<Suit, Rank>> anim[3];
    for (int step = 0; step < totalCards; ++step) {
        int pi = step % 3;
        anim[pi].push_back(deck.getCard(step));
        EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawThreePiles(anim[0], anim[1], anim[2], startY);
        int elapsed = (int)(std::time(nullptr) - startTime);
        EasyXGameScreen::drawStatusBar(
            std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsed);
        EasyXGameScreen::drawPanel(L"Dealing...");
        FlushBatchDraw();
        Sleep(50);
        Beep(1200, 15);
    }

    // round 3: skip merge, show piles with hover preview
    if (skipMerge) {
        ExMessage _msg;
        while (true) {
            int hoverPile = -1;
            while (peekmessage(&_msg, EM_MOUSE)) {
                if (_msg.message == WM_MOUSEMOVE) hoverPile = getHoveredPile(&_msg);
                if (_msg.message == WM_LBUTTONDOWN) { deckState = 0; return true; }
            }
            // cursor check every frame
            POINT _pt; GetCursorPos(&_pt); ScreenToClient(GetHWnd(), &_pt);
            ExMessage _cm; _cm.x = _pt.x; _cm.y = _pt.y;
            int cp = getHoveredPile(&_cm); if (cp > 0) hoverPile = cp;

            EasyXGameScreen::drawTableBackground();
            EasyXGameScreen::drawThreePiles(v[0], v[1], v[2], startY);
            int _el = (int)(std::time(nullptr) - startTime);
            EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, _el);

            if (hoverPile > 0) {
                int pi = hoverPile - 1;
                int py = EasyXGameScreen::getPanelArea().y + 15;
                int nc = (int)v[pi].size();
                int tw = nc * (EasyXGameScreen::CARD_W + 6) - 6;
                int sx2 = (WINDOW_WIDTH - tw) / 2; if (sx2 < 10) sx2 = 10;
                for (int k = 0; k < nc; ++k) {
                    wchar_t s2[4], r2[4]; bool rd;
                    EasyXGameScreen::cardToDisplay(v[pi][k], s2, r2, rd);
                    EasyXCardPainter::drawCard(sx2 + k * (EasyXGameScreen::CARD_W + 6), py, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, s2, r2, rd);
                }
                wchar_t lb[64]; swprintf_s(lb, L"Pile %d (%d cards) - click anywhere to continue", hoverPile, nc);
                setbkmode(TRANSPARENT); settextcolor(RGB(220, 190, 60)); settextstyle(16, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
                outtextxy(20, py + EasyXGameScreen::CARD_H + 5, lb);
            } else {
                EasyXGameScreen::drawPanel(L"Point to a pile to preview - Click to continue");
            }
            FlushBatchDraw(); Sleep(16);
        }
        deckState = 0;
        return true;
    }

    // player clicks piles in order: 1st->top, 2nd->mid, 3rd->bottom
    int clickedCount = 0;
    bool pilesRemaining[3] = { true, true, true };
    int mergeOrder[3] = { 0, 0, 0 }; // which pile goes to top/mid/bottom

    while (clickedCount < 3) {
        int hoveredPile = -1;
        bool pauseClicked = false;
        ExMessage msg;
        while (peekmessage(&msg, EM_MOUSE)) {
            if (msg.message == WM_MOUSEMOVE) {
                hoveredPile = getHoveredPile(&msg);
            }
            if (msg.message == WM_LBUTTONDOWN) {
                int bar = EasyXGameScreen::handleStatusBarClick(msg);
                if (bar == 1) pauseClicked = true;
                else if (bar == 2) EasyXGameScreen::toggleHideCards();
                else {
                    int p = getHoveredPile(&msg);
                    if (p > 0 && pilesRemaining[p - 1]) {
                        // this pile clicked - assign to merge order
                        mergeOrder[clickedCount] = p - 1; // 0-indexed
                        pilesRemaining[p - 1] = false;
                        clickedCount++;
                        Beep(800, 30);
                    }
                }
            }
        }

        if (pauseClicked) {
            int elapsed = (int)(std::time(nullptr) - startTime);
            if (handlePauseEasyX(elapsed)) return false;
            if (exitRequested) return false;
        }

        // draw
        EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawThreePiles(
            pilesRemaining[0] ? v[0] : std::vector<Card<Suit, Rank>>(),
            pilesRemaining[1] ? v[1] : std::vector<Card<Suit, Rank>>(),
            pilesRemaining[2] ? v[2] : std::vector<Card<Suit, Rank>>(),
            startY);
        int elapsed = (int)(std::time(nullptr) - startTime);
        EasyXGameScreen::drawStatusBar(
            std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsed);

        wchar_t audMsg[128];
        swprintf_s(audMsg, L"Audience's card is in Pile %d. Click piles: 1st=Top, 2nd=Mid, 3rd=Bot", audiencePile);
        EasyXGameScreen::drawPanel(audMsg);

        // hover pile preview (show cards at bottom of card area)
        if (hoveredPile > 0 && pilesRemaining[hoveredPile - 1]) {
            int pi = hoveredPile - 1;
            int previewY = EasyXGameScreen::getCardArea().y + EasyXGameScreen::getCardArea().h - 100;
            int nCards = (int)v[pi].size();
            int bigW = EasyXGameScreen::CARD_W;
            int bigH = EasyXGameScreen::CARD_H;
            int totalW = nCards * (bigW + 6) - 6;
            int sx = (WINDOW_WIDTH - totalW) / 2;
            if (sx < 10) sx = 10;
            for (int k = 0; k < nCards; ++k) {
                wchar_t s[4], r[4]; bool red;
                EasyXGameScreen::cardToDisplay(v[pi][k], s, r, red);
                EasyXCardPainter::drawCard(sx + k * (bigW + 6), previewY, bigW - 10, bigH - 10, s, r, red);
            }
        }

        FlushBatchDraw();
        Sleep(16);
    }
    // card sound closed

    // merge: mergeOrder[0]=top, [1]=mid, [2]=bottom
    Deck<Card<Suit, Rank>> merged =
        piles[mergeOrder[0]] + piles[mergeOrder[1]] + piles[mergeOrder[2]];
    deck = merged;
    deckState = 0;

    // show merged result briefly (all cards in grid)
    std::vector<Card<Suit, Rank>> mergedV;
    for (int i = 0; i < deck.getSize(); ++i) mergedV.push_back(deck.getCard(i));
    EasyXGameScreen::drawTableBackground();
    int elapsed2 = (int)(std::time(nullptr) - startTime);
    EasyXGameScreen::drawStatusBar(
        std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsed2);
    EasyXGameScreen::drawCardGrid(mergedV, 7, EasyXGameScreen::getCardArea().y + 10);
    EasyXGameScreen::drawPanel(L"Cards merged! Click to continue...");
    FlushBatchDraw();
    { ExMessage _m; while (true) { peekmessage(&_m, EM_MOUSE); if (_m.message == WM_LBUTTONDOWN) break; Sleep(16); } }

    return true;
}

// ---- reveal ----
void EasyXIMMagician::revealCardEasyX() {
    // show initial deck, player clicks their guess
    std::vector<Card<Suit, Rank>> initCards;
    for (int i = 0; i < initialDeck.getSize(); ++i)
        initCards.push_back(initialDeck.getCard(i));

    int guess = -1;
    while (guess < 0) {
        bool paused = false;
        ExMessage msg;
        // draw
        EasyXGameScreen::drawTableBackground();
        int elapsed = (int)(std::time(nullptr) - startTime);
        EasyXGameScreen::drawStatusBar(
            std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsed);
        EasyXGameScreen::drawCardGrid(initCards, 7, EasyXGameScreen::getCardArea().y + 10);
        EasyXGameScreen::drawPanel(L"Click the card the audience chose (1-21)");
        FlushBatchDraw();
        // check clicks
        while (peekmessage(&msg, EM_MOUSE)) {
            if (msg.message == WM_LBUTTONDOWN) {
                int bar = EasyXGameScreen::handleStatusBarClick(msg);
                if (bar == 1) {
                    if (handlePauseEasyX((int)(std::time(nullptr) - startTime))) { guess = N; break; }
                    if (exitRequested) return;
                } else if (bar == 2) {
                    EasyXGameScreen::toggleHideCards();
                } else {
                    int startY = EasyXGameScreen::getCardArea().y + 10;
                    int cols = 7, gapX = 8, gapY = 8;
                    int totalW = cols * (EasyXGameScreen::CARD_W + gapX) - gapX;
                    int startX = (WINDOW_WIDTH - totalW) / 2;
                    if (startX < 10) startX = 10;
                    for (int i = 0; i < N; ++i) {
                        int row = i / cols, col = i % cols;
                        int cx = startX + col * (EasyXGameScreen::CARD_W + gapX);
                        int cy = startY + row * (EasyXGameScreen::CARD_H + gapY + 16);
                        if (msg.x >= cx && msg.x <= cx + EasyXGameScreen::CARD_W && msg.y >= cy && msg.y <= cy + EasyXGameScreen::CARD_H) {
                            guess = i;
                            break;
                        }
                    }
                }
            }
        }
        if (guess >= 0 || exitRequested || restartRequested) break;
        Sleep(16);
    }
    if (exitRequested) return;
    if (restartRequested) return;

    // result
    guessedCorrectly = (initCards[guess] == chosenCard);
    elapsedSeconds = (int)(std::time(nullptr) - startTime);
    if (guessedCorrectly) { streak++; score += 10; Beep(800, 100); Beep(1200, 100); }
    else { streak = 0; score -= 5; Beep(300, 200); }

    EasyXGameScreen::drawTableBackground();
    EasyXGameScreen::drawStatusBar(
        std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsedSeconds);
    setbkmode(TRANSPARENT);
    if (guessedCorrectly) {
        settextcolor(RGB(100, 220, 100));
        settextstyle(32, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
        wchar_t res[128];
        swprintf_s(res, L"CORRECT! +10  Time: %ds", elapsedSeconds);
        outtextxy(40, 250, res);
    } else {
        settextcolor(RGB(220, 80, 80));
        settextstyle(32, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
        wchar_t res[128];
        swprintf_s(res, L"WRONG! -5 (Card was %s %s)", L"...", L"...");
        // get card display
        wchar_t ss[4], rr[4]; bool red;
        EasyXGameScreen::cardToDisplay(chosenCard, ss, rr, red);
        swprintf_s(res, L"WRONG! -5 (Was: %s %s)", ss, rr);
        outtextxy(40, 250, res);
    }
    EasyXGameScreen::drawPanel(L"Click to continue...");
    FlushBatchDraw();
    { ExMessage _m; while (true) { peekmessage(&_m, EM_MOUSE); if (_m.message == WM_LBUTTONDOWN) break; Sleep(16); } }
}

// ---- full game flow ----
void EasyXIMMagician::run() {
    bool playing = true;
    while (playing) {
        if (currentStep == 0) {
            playCount++;
            initDeck();
            startTime = std::time(nullptr);
        }

        if (currentStep == 0) {
            // show initial 21 cards
            std::vector<Card<Suit, Rank>> allCards;
            for (int i = 0; i < deck.getSize(); ++i)
                allCards.push_back(deck.getCard(i));

            bool waiting = true;
            ExMessage msg;
            while (waiting) {
                while (peekmessage(&msg, EM_MOUSE)) {
                    if (msg.message == WM_LBUTTONDOWN) {
                        int bar = EasyXGameScreen::handleStatusBarClick(msg);
                        if (bar == 1) {
                            const wchar_t* btns[] = { L"Resume", L"Restart", L"Save & Exit", L"Exit (No Save)" };
                            int c = EasyXGameScreen::waitForButtonChoice(L"PAUSED", btns, 4);
                            if (c == 1) { restartRequested = true; waiting = false; break; }
                            if (c >= 2) { exitRequested = true; saveRequested = (c == 2); playing = false; waiting = false; break; }
                        } else if (bar == 2) { EasyXGameScreen::toggleHideCards(); }
                        else { waiting = false; }
                    }
                }
                if (!waiting) break;
                EasyXGameScreen::drawTableBackground();
                int elapsed = (int)(std::time(nullptr) - startTime);
                wchar_t sb[128];
                swprintf_s(sb, L"%s  Score: %d  Streak: %d  Time: %ds",
                    std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsed);
                EasyXGameScreen::drawStatusBar(sb, score, streak);
                EasyXGameScreen::drawCardGrid(allCards, 7, EasyXGameScreen::getCardArea().y + 10);
                EasyXGameScreen::drawPanel(L"The audience has chosen a card mentally. Click anywhere to start.");
                FlushBatchDraw();
                Sleep(16);
            }
            if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            currentStep = 1;
        }

        // round 1
        if (currentStep <= 1) {
            currentStep = 1;
            if (!doRoundEasyX(1)) { if (exitRequested) { if (saveRequested) saveGameToFile(); playing = false; break; } if (restartRequested) { restartRequested = false; currentStep = 0; continue; } }
            currentStep = 2;
        }
        // round 2
        if (currentStep <= 2) {
            currentStep = 2;
            if (!doRoundEasyX(2)) { if (exitRequested) { if (saveRequested) saveGameToFile(); playing = false; break; } if (restartRequested) { restartRequested = false; currentStep = 0; continue; } }
            currentStep = 3;
        }
        // round 3 (no merge)
        if (currentStep <= 3) {
            currentStep = 3;
            if (!doRoundEasyX(3, true)) { if (exitRequested) { if (saveRequested) saveGameToFile(); playing = false; break; } if (restartRequested) { restartRequested = false; currentStep = 0; continue; } }
            // reveal
            revealCardEasyX();
            if (exitRequested) { if (saveRequested) saveGameToFile(); playing = false; break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
        }

        // replay
        const wchar_t* btns[] = { L"Play Again", L"Exit" };
        int c = EasyXGameScreen::waitForButtonChoice(
            guessedCorrectly ? L"Great! Play again?" : L"Try again?", btns, 2);
        if (c == 0) { currentStep = 0; }
        else { playing = false; }
    }
}
