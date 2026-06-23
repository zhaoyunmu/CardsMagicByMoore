#include "EasyXLuckyStayTrick.h"
#include "EasyXUI.h"
#include <ctime>

EasyXLuckyStayTrick::EasyXLuckyStayTrick() : LuckyStayTrick() {
    for (int i = 0; i < 8; ++i) m_isTopHalf[i] = (i < 4);
}

void EasyXLuckyStayTrick::initHalfTracking() {
    for (int i = 0; i < 8; ++i) m_isTopHalf[i] = (i < 4);
}
void EasyXLuckyStayTrick::rotateHalfTracking() {
    bool first = m_isTopHalf[0];
    for (int i = 0; i < 7; ++i) m_isTopHalf[i] = m_isTopHalf[i + 1];
    m_isTopHalf[7] = first;
}
void EasyXLuckyStayTrick::removeFirstHalfTracking() {
    for (int i = 0; i < 7; ++i) m_isTopHalf[i] = m_isTopHalf[i + 1];
}
void EasyXLuckyStayTrick::insertAfterHalfTracking(int n, int m) {
    bool tmp[8]; int sz = deck.getSize();
    for (int i = 0; i < n; ++i) tmp[i] = m_isTopHalf[i];
    for (int i = n; i <= m; ++i) m_isTopHalf[i - n] = m_isTopHalf[i];
    for (int i = 0; i < n; ++i) m_isTopHalf[m - n + 1 + i] = tmp[i];
}

// draw a half-card: only top half (isTop=true) or only bottom half (isTop=false)
static void drawHalfCardAt(int x, int y, int w, int h, const Card<Suit, Rank>& card, bool isTop) {
    wchar_t s[4], r[4]; bool red;
    EasyXGameScreen::cardToDisplay(card, s, r, red);
    int visibleH = h / 2 - 2;
    if (isTop) {
        HRGN rgn = CreateRectRgn(x, y, x + w, y + visibleH);
        setcliprgn(rgn); DeleteObject(rgn);
        EasyXCardPainter::drawCard(x, y, w, h, s, r, red);
        setcliprgn(NULL);
    } else {
        int offset = y + h / 2 + 2;
        HRGN rgn = CreateRectRgn(x, offset, x + w, offset + visibleH);
        setcliprgn(rgn); DeleteObject(rgn);
        EasyXCardPainter::drawCard(x, y, w, h, s, r, red);
        setcliprgn(NULL);
    }
    // torn edge line
    setlinecolor(RGB(70, 70, 70));
    setlinestyle(PS_DASH, 1);
    line(x, y + h / 2, x + w, y + h / 2);
}

void EasyXLuckyStayTrick::drawHalfCardRow(const std::vector<Card<Suit, Rank>>& cards, int startY) {
    int n = (int)cards.size();
    int totalW = n * (EasyXGameScreen::CARD_W + 8) - 8;
    int startX = (WINDOW_WIDTH - totalW) / 2;
    if (startX < 10) startX = 10;
    for (int i = 0; i < n; ++i)
        drawHalfCardAt(startX + i * (EasyXGameScreen::CARD_W + 8), startY,
            EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, cards[i],
            i < 8 ? m_isTopHalf[i] : true);
}

std::vector<Card<Suit, Rank>> EasyXLuckyStayTrick::deckToVector() {
    std::vector<Card<Suit, Rank>> v;
    for (int i = 0; i < deck.getSize(); ++i) v.push_back(deck.getCard(i));
    return v;
}

bool EasyXLuckyStayTrick::checkPauseClick() {
    ExMessage msg;
    while (peekmessage(&msg, EM_MOUSE)) {
        int bar = EasyXGameScreen::handleStatusBarClick(msg);
        if (bar == 1) return true;
        if (bar == 2) EasyXGameScreen::toggleHideCards();
    }
    return false;
}

bool EasyXLuckyStayTrick::handlePauseEasyX() {
    const wchar_t* btns[] = { L"Resume", L"Restart", L"Save & Exit", L"Exit (No Save)" };
    int c = EasyXGameScreen::waitForButtonChoice(L"PAUSED", btns, 4);
    if (c == 1) { restartRequested = true; return true; }
    if (c == 2) { saveRequested = true; exitRequested = true; return true; }
    if (c == 3) { exitRequested = true; return true; }
    return false;
}

void EasyXLuckyStayTrick::waitClick() {
    ExMessage _m;
    while (true) { peekmessage(&_m, EM_MOUSE); if (_m.message == WM_LBUTTONDOWN) break; Sleep(16); }
}

void EasyXLuckyStayTrick::animateRotateLeft(int times, int delayMs) {
    for (int t = 0; t < times; ++t) {
        Card<Suit, Rank> first = deck.getCard(0);
        deck.removeFirstCard();
        deck.addCard(first);
        rotateHalfTracking();
        auto cards = deckToVector();
        EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
        drawHalfCardRow(cards, EasyXGameScreen::getCardArea().y + 30);
        wchar_t buf[64]; swprintf_s(buf, L"Moving card %d/%d...", t + 1, times);
        EasyXGameScreen::drawPanel(buf);
        FlushBatchDraw();
        Sleep(delayMs);
    }
}

void EasyXLuckyStayTrick::animateRemoveFirst(const wchar_t* label, int delayMs) {
    int n = deck.getSize();
    if (n <= 0) return;
    auto cards = deckToVector();
    int startY = EasyXGameScreen::getCardArea().y + 30;
    int totalW = n * (EasyXGameScreen::CARD_W + 8) - 8;
    int startX = (WINDOW_WIDTH - totalW) / 2;
    if (startX < 10) startX = 10;
    for (float t = 0; t <= 1.0f; t += 0.15f) {
        EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
        int cx = startX;
        for (int i = 1; i < n; ++i) {
            drawHalfCardAt(cx, startY, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, cards[i], m_isTopHalf[i]);
            cx += EasyXGameScreen::CARD_W + 8;
        }
        float flyX = startX + t * (WINDOW_WIDTH - startX + 100);
        float flyY = startY - t * 50;
        drawHalfCardAt((int)flyX, (int)flyY, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, cards[0], m_isTopHalf[0]);
        if (label) EasyXGameScreen::drawPanel(label);
        FlushBatchDraw();
        Sleep(delayMs);
    }
    deck.removeFirstCard();
    removeFirstHalfTracking();
    auto remain = deckToVector();
    EasyXGameScreen::drawTableBackground();
    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
    drawHalfCardRow(remain, startY);
    if (label) EasyXGameScreen::drawPanel(label);
    FlushBatchDraw();
    Sleep(300);
}

void EasyXLuckyStayTrick::animateTear(int delayMs) {
    std::vector<Card<Suit, Rank>> halfCards;
    for (int i = 0; i < half.getSize(); ++i) halfCards.push_back(half.getCard(i));
    int startY = EasyXGameScreen::getCardArea().y + 30;

    EasyXGameScreen::drawTableBackground();
    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
    int n4 = (int)halfCards.size();
    int totalW4 = n4 * (EasyXGameScreen::CARD_W + 8) - 8;
    int startX4 = (WINDOW_WIDTH - totalW4) / 2;
    if (startX4 < 10) startX4 = 10;
    for (int i = 0; i < n4; ++i) {
        wchar_t s[4], r[4]; bool red;
        EasyXGameScreen::cardToDisplay(halfCards[i], s, r, red);
        EasyXCardPainter::drawCard(startX4 + i * (EasyXGameScreen::CARD_W + 8), startY,
            EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, s, r, red);
    }
    EasyXGameScreen::drawPanel(L"These 4 cards will be torn in half...");
    FlushBatchDraw();
    Sleep(1200);

    auto deckCards = deckToVector();
    for (float t = 0; t <= 1.0f; t += 0.1f) {
        EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
        for (int i = 0; i < n4; ++i) {
            int cx = startX4 + i * (EasyXGameScreen::CARD_W + 8);
            int cy = startY;
            wchar_t s[4], r[4]; bool red;
            EasyXGameScreen::cardToDisplay(halfCards[i], s, r, red);
            int gap = (int)(t * 8);
            HRGN topRgn = CreateRectRgn(cx, cy, cx + EasyXGameScreen::CARD_W, cy + EasyXGameScreen::CARD_H / 2);
            setcliprgn(topRgn); DeleteObject(topRgn);
            EasyXCardPainter::drawCard(cx, cy, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, s, r, red);
            setcliprgn(NULL);
            int bottomY = cy + EasyXGameScreen::CARD_H / 2 + gap;
            HRGN botRgn = CreateRectRgn(cx, bottomY, cx + EasyXGameScreen::CARD_W, bottomY + EasyXGameScreen::CARD_H / 2);
            setcliprgn(botRgn); DeleteObject(botRgn);
            EasyXCardPainter::drawCard(cx, cy + gap, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, s, r, red);
            setcliprgn(NULL);
            setlinecolor(RGB(60, 60, 60)); setlinestyle(PS_DASH, 1);
            line(cx, cy + EasyXGameScreen::CARD_H / 2 + gap / 2, cx + EasyXGameScreen::CARD_W, cy + EasyXGameScreen::CARD_H / 2 + gap / 2);
        }
        EasyXGameScreen::drawPanel(L"Tearing cards in half...");
        FlushBatchDraw();
        Sleep(delayMs);
    }
    Sleep(300);
    // show 8 half-cards: first 4 = top halves, last 4 = bottom halves
    initHalfTracking();
    EasyXGameScreen::drawTableBackground();
    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
    drawHalfCardRow(deckCards, startY);
    EasyXGameScreen::drawPanel(L"8 half-cards! Top row = top halves, bottom row = bottom halves");
    FlushBatchDraw();
    Sleep(1000);
}

// ---- run ----
void EasyXLuckyStayTrick::run() {
    bool playing = true;
    while (playing) {
        if (currentStep == 0) { playCount++; initTrick(); }

        if (currentStep == 0) {
            animateTear();
            currentStep = 2;
        }
        if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
        if (restartRequested) { restartRequested = false; currentStep = 0; continue; }

        if (currentStep <= 2) {
            currentStep = 2;
            const wchar_t* nums[] = { L"1",L"2",L"3",L"4",L"5",L"6",L"7",L"8",L"9",L"10" };
            int choice = EasyXGameScreen::waitForButtonChoice(L"How many letters in your name?", nums, 10);
            if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            animateRotateLeft(choice + 1, 50);
            // step 3: insert three
            auto before3 = deckToVector();
            deck.insertFirstNAfterM(3, 3);
            insertAfterHalfTracking(3, 3);
            auto after3 = deckToVector();
            EasyXGameScreen::drawTableBackground();
            EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
            drawHalfCardRow(after3, EasyXGameScreen::getCardArea().y + 30);
            EasyXGameScreen::drawPanel(L"3 cards inserted into middle!");
            FlushBatchDraw(); Sleep(600);
            // step 4: hide card
            step4_hideCard();
            removeFirstHalfTracking();
            auto after4 = deckToVector();
            EasyXGameScreen::drawTableBackground();
            EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
            drawHalfCardRow(after4, EasyXGameScreen::getCardArea().y + 30);
            wchar_t hc[64]; wchar_t ss[4], rr[4]; bool red;
            EasyXGameScreen::cardToDisplay(hiddenCard, ss, rr, red);
            swprintf_s(hc, L"Remember: %s %s (hidden from deck)", ss, rr);
            EasyXGameScreen::drawPanel(hc);
            FlushBatchDraw(); waitClick();
            currentStep = 5;
        }
        if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
        if (restartRequested) { restartRequested = false; currentStep = 0; continue; }

        if (currentStep <= 5) {
            currentStep = 5;
            const wchar_t* genders[] = { L"Boy (remove 1)", L"Girl (remove 2)" };
            int gender = EasyXGameScreen::waitForButtonChoice(L"Select your gender:", genders, 2);
            if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            int discard = (gender == 0) ? 1 : 2;
            for (int i = 0; i < discard; ++i)
                animateRemoveFirst(gender == 0 ? L"Boy! Removing 1 card..." : L"Girl! Removing 2 cards...");
            step6_belucky();
            step7_goodLuck();

            auto final = deckToVector();
            EasyXGameScreen::drawTableBackground();
            EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
            bool correct = (hasHiddenCard && final.size() > 0 && final[0] == hiddenCard);
            if (correct) { streak++; score += 10; Beep(800, 100); Beep(1200, 100); }
            else { streak = 0; score -= 5; Beep(300, 200); }
            setbkmode(TRANSPARENT);
            if (correct) {
                wchar_t res[128]; swprintf_s(res, L"MAGIC! The cards match! +10 (Score: %d, Streak: %d)", score, streak);
                settextcolor(RGB(100, 220, 100)); settextstyle(28, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
                outtextxy(40, 250, res);
            } else {
                wchar_t res[128]; swprintf_s(res, L"No match... -5 (Score: %d)", score);
                settextcolor(RGB(220, 80, 80)); settextstyle(28, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
                outtextxy(40, 250, res);
            }
            EasyXGameScreen::drawPanel(L"Click to continue...");
            FlushBatchDraw(); waitClick();

            const wchar_t* btns[] = { L"Play Again", L"Exit" };
            int c = EasyXGameScreen::waitForButtonChoice(correct ? L"Amazing! Play again?" : L"Try again?", btns, 2);
            if (c == 0) { currentStep = 0; hasHiddenCard = false; }
            else { playing = false; }
        }
    }
}
