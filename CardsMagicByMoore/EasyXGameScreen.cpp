#include "EasyXGameScreen.h"
#include "EasyXUI.h"
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

// ==================== 布局区域 ====================

GameRegion EasyXGameScreen::getStatusBar() {
    return { 0, 0, WINDOW_WIDTH, STATUS_H };
}

GameRegion EasyXGameScreen::getCardArea() {
    return { 0, STATUS_H, WINDOW_WIDTH, WINDOW_HEIGHT - STATUS_H - PANEL_H };
}

GameRegion EasyXGameScreen::getPanelArea() {
    return { 0, WINDOW_HEIGHT - PANEL_H, WINDOW_WIDTH, PANEL_H };
}

// ==================== 背景 ====================

void EasyXGameScreen::drawTableBackground() {
    for (int y = 0; y < WINDOW_HEIGHT; ++y) {
        float t = (float)y / WINDOW_HEIGHT;
        int r = (int)(15 * (1 - t) + 25 * t);
        int g = (int)(90 * (1 - t) + 115 * t);
        int b = (int)(45 * (1 - t) + 60 * t);
        setlinecolor(RGB(r, g, b));
        line(0, y, WINDOW_WIDTH, y);
    }
    setlinecolor(RGB(30, 110, 60));
    setlinestyle(PS_SOLID, 1);
    for (int x = 0; x < WINDOW_WIDTH; x += 60) {
        line(x, 0, x, WINDOW_HEIGHT);
    }
    for (int y = 0; y < WINDOW_HEIGHT; y += 60) {
        line(0, y, WINDOW_WIDTH, y);
    }
}

// ==================== 隐藏牌面 ====================
bool EasyXGameScreen::s_hideCards = false;

bool EasyXGameScreen::isHideCards() { return s_hideCards; }
void EasyXGameScreen::toggleHideCards() { s_hideCards = !s_hideCards; }
void EasyXGameScreen::setHideCards(bool hide) { s_hideCards = hide; }

// ==================== 状态栏 ====================

void EasyXGameScreen::drawStatusBar(const wchar_t* player, int score, int streak, int elapsedSec) {
    auto r = getStatusBar();
    setfillcolor(RGB(15, 50, 30));
    solidrectangle(r.x, r.y, r.x + r.w, r.y + r.h);
    setlinecolor(RGB(30, 80, 50));
    setlinestyle(PS_SOLID, 1);
    line(r.x, r.y + r.h, r.x + r.w, r.y + r.h);

    // get cursor for hover detection
    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(GetHWnd(), &pt);
    ExMessage cursorMsg;
    cursorMsg.x = pt.x;
    cursorMsg.y = pt.y;
    int hover = getStatusBarHover(cursorMsg);

    // pause button (left)
    bool pauseHover = (hover == 1);
    setbkmode(TRANSPARENT);
    settextcolor(pauseHover ? RGB(255, 220, 100) : RGB(200, 200, 200));
    settextstyle(pauseHover ? 17 : 16, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
    outtextxy(12, 14, L"[Pause]");

    // timer (between center and right)
    if (elapsedSec >= 0) {
        settextcolor(RGB(180, 220, 180));
        settextstyle(16, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
        wchar_t timeStr[32];
        swprintf_s(timeStr, L"Time: %ds", elapsedSec);
        // place it just left of the hide button
        int hideW = textwidth(s_hideCards ? L"[Hide: ON]" : L"[Hide: OFF]");
        int timeW = textwidth(timeStr);
        outtextxy(r.x + r.w - hideW - timeW - 24, 14, timeStr);
    }

    // hide-cards button (right)
    bool hideHover = (hover == 2);
    const wchar_t* hideLabel = s_hideCards ? L"[Hide: ON]" : L"[Hide: OFF]";
    settextcolor(hideHover ? RGB(255, 220, 100) : RGB(200, 200, 200));
    settextstyle(hideHover ? 17 : 16, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
    int hideW = textwidth(hideLabel);
    outtextxy(r.x + r.w - hideW - 12, 14, hideLabel);

    // center player info
    settextcolor(TEXT_GOLD);
    settextstyle(18, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
    wchar_t info[256];
    swprintf_s(info, 256, L"%s  Score: %d  Streak: %d", player, score, streak);
    int iw = textwidth(info);
    outtextxy((WINDOW_WIDTH - iw) / 2, 13, info);
}

int EasyXGameScreen::getStatusBarHover(const ExMessage& msg) {
    if (msg.y >= 5 && msg.y <= STATUS_H - 5) {
        if (msg.x >= 5 && msg.x <= 80) return 1;  // pause
        int hideW = textwidth(L"[Hide: ON]");
        int hideX = WINDOW_WIDTH - hideW - 12;
        if (msg.x >= hideX - 5 && msg.x <= hideX + hideW + 5) return 2;  // hide toggle
    }
    return 0;
}

int EasyXGameScreen::handleStatusBarClick(const ExMessage& msg) {
    return getStatusBarHover(msg);
}

// ==================== 卡牌 ====================

void EasyXGameScreen::cardToDisplay(const Card<Suit, Rank>& card,
    wchar_t* outSuit, wchar_t* outRank, bool& outIsRed) {
    switch (card.getSuit()) {
    case Suit::SPADE:   outSuit[0] = 0x2660; outSuit[1] = 0; outIsRed = false; break;
    case Suit::HEART:   outSuit[0] = 0x2665; outSuit[1] = 0; outIsRed = true; break;
    case Suit::DIAMOND: outSuit[0] = 0x2666; outSuit[1] = 0; outIsRed = true; break;
    case Suit::CLUB:    outSuit[0] = 0x2663; outSuit[1] = 0; outIsRed = false; break;
    default:            outSuit[0] = L'?';    outSuit[1] = 0; outIsRed = false; break;
    }
    int r = (int)card.getRank();
    switch (r) {
    case 1:  wcscpy_s(outRank, 4, L"A");  break;
    case 11: wcscpy_s(outRank, 4, L"J");  break;
    case 12: wcscpy_s(outRank, 4, L"Q");  break;
    case 13: wcscpy_s(outRank, 4, L"K");  break;
    default: swprintf_s(outRank, 4, L"%d", r); break;
    }
}

void EasyXGameScreen::drawCardAt(int x, int y, const Card<Suit, Rank>& card, bool faceUp) {
    if (!faceUp) {
        EasyXCardPainter::drawCardBack(x, y, CARD_W, CARD_H);
        return;
    }
    wchar_t suitStr[4] = {}, rankStr[4] = {};
    bool isRed;
    cardToDisplay(card, suitStr, rankStr, isRed);
    EasyXCardPainter::drawCard(x, y, CARD_W, CARD_H, suitStr, rankStr, isRed);
}

void EasyXGameScreen::drawCardNumber(int cx, int cy, int num) {
    setbkmode(TRANSPARENT);
    settextcolor(RGB(180, 200, 180));
    settextstyle(12, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
    wchar_t buf[8];
    swprintf_s(buf, L"%d", num + 1);
    int nw = textwidth(buf);
    outtextxy(cx + (CARD_W - nw) / 2, cy + CARD_H + 4, buf);
}

// ==================== 布局 ====================

void EasyXGameScreen::drawCardRow(const std::vector<Card<Suit, Rank>>& cards, int startY) {
    int n = (int)cards.size();
    int totalW = n * (CARD_W + 8) - 8;
    int startX = (WINDOW_WIDTH - totalW) / 2;
    if (startX < 10) startX = 10;
    for (int i = 0; i < n; ++i) {
        int cx = startX + i * (CARD_W + 8);
        drawCardAt(cx, startY, cards[i], true);
        drawCardNumber(cx, startY, i);
    }
}

void EasyXGameScreen::drawThreePiles(const std::vector<Card<Suit, Rank>>& p1,
    const std::vector<Card<Suit, Rank>>& p2,
    const std::vector<Card<Suit, Rank>>& p3, int startY,
    bool forceFaceUp) {
    int gap = 20;
    int pileW = (WINDOW_WIDTH - gap * 4) / 3;
    int startX = gap;

    bool faceUp = forceFaceUp ? true : !s_hideCards;
    auto drawPile = [&](int sx, const std::vector<Card<Suit, Rank>>& pile, const wchar_t* label) {
        for (size_t i = 0; i < pile.size(); ++i) {
            int cx = sx + (pileW - CARD_W) / 2;
            int cy = startY + (int)i * 8;
            drawCardAt(cx, cy, pile[i], faceUp);
        }
        drawPileLabel(sx, startY, pileW, label, false);
    };

    drawPile(startX, p1, L"Pile 1");
    drawPile(startX + pileW + gap, p2, L"Pile 2");
    drawPile(startX + (pileW + gap) * 2, p3, L"Pile 3");
}

void EasyXGameScreen::drawPileLabel(int x, int y, int w, const wchar_t* label, bool highlight) {
    setbkmode(TRANSPARENT);
    settextcolor(highlight ? RGB(220, 190, 60) : RGB(160, 190, 160));
    settextstyle(16, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
    int lw = textwidth(label);
    outtextxy(x + (w - lw) / 2, y - 22, label);
}

void EasyXGameScreen::drawCardGrid(const std::vector<Card<Suit, Rank>>& cards, int cols, int startY) {
    int n = (int)cards.size();
    int rows = (n + cols - 1) / cols;
    int gapX = 8, gapY = 8;
    int totalW = cols * (CARD_W + gapX) - gapX;
    int startX = (WINDOW_WIDTH - totalW) / 2;
    if (startX < 10) startX = 10;
    for (int i = 0; i < n; ++i) {
        int row = i / cols, col = i % cols;
        int cx = startX + col * (CARD_W + gapX);
        int cy = startY + row * (CARD_H + gapY + 16);
        drawCardAt(cx, cy, cards[i], true);
        drawCardNumber(cx, cy, i);
    }
}

// ==================== 面板 ====================

void EasyXGameScreen::drawPanel(const wchar_t* message) {
    auto r = getPanelArea();
    setfillcolor(RGB(15, 45, 30));
    setlinecolor(RGB(30, 80, 50));
    setlinestyle(PS_SOLID, 1);
    solidrectangle(r.x, r.y, r.x + r.w, r.y + r.h);
    line(r.x, r.y, r.x + r.w, r.y);
    setbkmode(TRANSPARENT);
    settextcolor(RGB(220, 230, 220));
    settextstyle(20, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
    outtextxy(20, r.y + 15, message);
}

void EasyXGameScreen::drawPanelWithButtons(const wchar_t* message,
    const wchar_t* buttons[], int btnCount, int hoveredBtn) {
    auto r = getPanelArea();
    setfillcolor(RGB(15, 45, 30));
    setlinecolor(RGB(30, 80, 50));
    solidrectangle(r.x, r.y, r.x + r.w, r.y + r.h);
    line(r.x, r.y, r.x + r.w, r.y);
    setbkmode(TRANSPARENT);
    settextcolor(RGB(220, 230, 220));
    settextstyle(20, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
    outtextxy(20, r.y + 10, message);

    int maxW = (r.w - (btnCount + 1) * 15) / btnCount;
    int btnW = (160 < maxW) ? 160 : maxW;
    int btnH = 40;
    int totalW = btnCount * (btnW + 15) - 15;
    int startX = (WINDOW_WIDTH - totalW) / 2;
    int btnY = r.y + r.h - btnH - 15;

    for (int i = 0; i < btnCount; ++i) {
        int bx = startX + i * (btnW + 15);
        bool hover = (i == hoveredBtn);
        setfillcolor(hover ? RGB(70, 100, 140) : RGB(45, 70, 95));
        setlinecolor(hover ? RGB(220, 190, 60) : RGB(70, 95, 120));
        setlinestyle(PS_SOLID, 2);
        solidroundrect(bx, btnY, bx + btnW, btnY + btnH, 8, 8);
        roundrect(bx, btnY, bx + btnW, btnY + btnH, 8, 8);
        settextcolor(RGB(240, 240, 240));
        settextstyle(18, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
        int bw = textwidth(buttons[i]);
        outtextxy(bx + (btnW - bw) / 2, btnY + (btnH - 24) / 2, buttons[i]);
    }
}

// ==================== 交互 ====================

int EasyXGameScreen::waitForPileChoice() {
    ExMessage msg;
    auto cardR = getCardArea();
    int pileW = (WINDOW_WIDTH - 80) / 3;
    int startX = 20;
    while (true) {
        while (peekmessage(&msg, EM_MOUSE)) {
            if (msg.message == WM_LBUTTONDOWN) {
                for (int i = 0; i < 3; ++i) {
                    int px = startX + i * pileW;
                    if (msg.x >= px && msg.x <= px + pileW && msg.y >= cardR.y && msg.y <= cardR.y + cardR.h)
                        return i + 1;
                }
            }
        }
        FlushBatchDraw();
        Sleep(16);
    }
}

int EasyXGameScreen::waitForCardChoice(const std::vector<Card<Suit, Rank>>& cards) {
    int n = (int)cards.size();
    int totalW = n * (CARD_W + 8) - 8;
    int startX = (WINDOW_WIDTH - totalW) / 2;
    if (startX < 10) startX = 10;
    int startY = getCardArea().y + 20;

    ExMessage msg;
    while (true) {
        while (peekmessage(&msg, EM_MOUSE)) {
            if (msg.message == WM_LBUTTONDOWN) {
                for (int i = 0; i < n; ++i) {
                    int cx = startX + i * (CARD_W + 8);
                    if (msg.x >= cx && msg.x <= cx + CARD_W && msg.y >= startY && msg.y <= startY + CARD_H)
                        return i;
                }
                // also check grid
                int cols = (n <= 7) ? n : 7;
                int rows = (n + cols - 1) / cols;
                int gapX = 8, gapY = 8;
                int totalW2 = cols * (CARD_W + gapX) - gapX;
                int startX2 = (WINDOW_WIDTH - totalW2) / 2;
                if (startX2 < 10) startX2 = 10;
                for (int i = 0; i < n; ++i) {
                    int row = i / cols, col = i % cols;
                    int cx2 = startX2 + col * (CARD_W + gapX);
                    int cy2 = startY + row * (CARD_H + gapY + 16);
                    if (msg.x >= cx2 && msg.x <= cx2 + CARD_W && msg.y >= cy2 && msg.y <= cy2 + CARD_H)
                        return i;
                }
            }
        }
        FlushBatchDraw();
        Sleep(16);
    }
}

int EasyXGameScreen::waitForButtonChoice(const wchar_t* message,
    const wchar_t* buttons[], int btnCount) {
    auto r = getPanelArea();
    int maxW = (r.w - (btnCount + 1) * 15) / btnCount;
    int btnW = (160 < maxW) ? 160 : maxW;
    int btnH = 40;
    int totalW = btnCount * (btnW + 15) - 15;
    int startX = (WINDOW_WIDTH - totalW) / 2;
    int btnY = r.y + r.h - btnH - 15;

    ExMessage msg;
    while (true) {
        int hovered = -1;
        while (peekmessage(&msg, EM_MOUSE)) {
            if (msg.message == WM_MOUSEMOVE) {
                for (int i = 0; i < btnCount; ++i) {
                    int bx = startX + i * (btnW + 15);
                    if (msg.x >= bx && msg.x <= bx + btnW && msg.y >= btnY && msg.y <= btnY + btnH)
                        hovered = i;
                }
            }
            if (msg.message == WM_LBUTTONDOWN) {
                int sc = handleStatusBarClick(msg);
                if (sc == 1) return -1; // pause
                if (sc == 2) { toggleHideCards(); return -2; }
                for (int i = 0; i < btnCount; ++i) {
                    int bx = startX + i * (btnW + 15);
                    if (msg.x >= bx && msg.x <= bx + btnW && msg.y >= btnY && msg.y <= btnY + btnH) {
                        Beep(1000, 20);
                        return i;
                    }
                }
            }
        }
        // check cursor every frame (even when mouse is stationary)
        {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(GetHWnd(), &pt);
            for (int i = 0; i < btnCount; ++i) {
                int bx = startX + i * (btnW + 15);
                if (pt.x >= bx && pt.x <= bx + btnW && pt.y >= btnY && pt.y <= btnY + btnH)
                    hovered = i;
            }
        }
        drawPanelWithButtons(message, buttons, btnCount, hovered);
        FlushBatchDraw();
        Sleep(16);
    }
}

void EasyXGameScreen::waitForConfirm(const wchar_t* message) {
    drawPanel(message);
    FlushBatchDraw();
    ExMessage msg;
    while (true) {
        while (peekmessage(&msg, EM_MOUSE)) {
            if (msg.message == WM_LBUTTONDOWN) return;
        }
        Sleep(16);
    }
}
