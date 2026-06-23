#include "EasyXIMMagician.h"
#include "EasyXUI.h"
#include <ctime>

EasyXIMMagician::EasyXIMMagician() : IMMagician() {}

// 获取鼠标悬浮在哪一叠牌，返回1/2/3，无悬浮返回-1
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

// 检测状态栏暂停按钮点击
bool EasyXIMMagician::checkPauseClick() {
    ExMessage msg;
    while (peekmessage(&msg, EM_MOUSE)) {
        int bar = EasyXGameScreen::handleStatusBarClick(msg);
        if (bar == 1) return true;
        if (bar == 2) EasyXGameScreen::toggleHideCards();
    }
    return false;
}

// 弹出暂停选择界面，处理暂停后的操作，扣除暂停时长
bool EasyXIMMagician::handlePauseEasyX(int elapsedSec) {
    time_t pauseStart = std::time(nullptr);
    const wchar_t* btns[] = { L"继续游戏", L"重新开始", L"保存并退出", L"不保存直接退出" };
    int c = EasyXGameScreen::waitForButtonChoice(L"游戏已暂停", btns, 4);
    time_t pauseEnd = std::time(nullptr);
    if (c == 0) { startTime += (pauseEnd - pauseStart); return false; }
    if (c == 1) { restartRequested = true; return true; }
    if (c == 2) { pauseElapsed = elapsedSec; saveRequested = true; exitRequested = true; return true; }
    if (c == 3) { exitRequested = true; return true; }
    return false;
}

// 绘制悬浮牌堆预览弹窗（和原版魔术逻辑一致）
static void drawPilePreview(const std::vector<Card<Suit, Rank>>& pile, int hoverNum) {
    int previewY = EasyXGameScreen::getPanelArea().y + 15;
    int nCards = (int)pile.size();
    int totalW = nCards * (EasyXGameScreen::CARD_W + 6) - 6;
    int sx = (WINDOW_WIDTH - totalW) / 2;
    if (sx < 10) sx = 10;
    for (int k = 0; k < nCards; ++k) {
        wchar_t ss[4], rr[4]; bool red;
        EasyXGameScreen::cardToDisplay(pile[k], ss, rr, red);
        EasyXCardPainter::drawCard(sx + k * (EasyXGameScreen::CARD_W + 6), previewY,
            EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, ss, rr, red);
    }
    wchar_t lbl[64];
    swprintf_s(lbl, L"第%d叠，共%d张牌", hoverNum, nCards);
    setbkmode(TRANSPARENT); settextcolor(RGB(220, 190, 60)); settextstyle(16, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
    outtextxy(20, previewY + EasyXGameScreen::CARD_H + 5, lbl);
}

// 单轮发牌、分堆、合并逻辑，skipMerge为true代表第三轮仅展示不合并
bool EasyXIMMagician::doRoundEasyX(int roundNum, bool skipMerge) {
    Deck<Card<Suit, Rank>> pile1(N / 3), pile2(N / 3), pile3(N / 3);
    deck.splitIntoThreePiles(pile1, pile2, pile3);
    Deck<Card<Suit, Rank>> piles[3] = { pile1, pile2, pile3 };

    std::vector<Card<Suit, Rank>> v[3];
    for (int i = 0; i < pile1.getSize(); ++i) v[0].push_back(pile1.getCard(i));
    for (int i = 0; i < pile2.getSize(); ++i) v[1].push_back(pile2.getCard(i));
    for (int i = 0; i < pile3.getSize(); ++i) v[2].push_back(pile3.getCard(i));

    int audiencePile = 0;
    for (int p = 0; p < 3; ++p)
        for (int c = 0; c < piles[p].getSize(); ++c)
            if (piles[p].getCard(c) == chosenCard) { audiencePile = p + 1; break; }

    int totalCards = pile1.getSize() + pile2.getSize() + pile3.getSize();
    int startY = EasyXGameScreen::getCardArea().y + (EasyXGameScreen::getCardArea().h - 220) / 2;

    // 发牌动画
    std::vector<Card<Suit, Rank>> anim[3];
    for (int step = 0; step < totalCards; ++step) {
        int pi = step % 3;
        anim[pi].push_back(deck.getCard(step));
        EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawThreePiles(anim[0], anim[1], anim[2], startY);
        int elapsed = (int)(std::time(nullptr) - startTime);
        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsed);
        EasyXGameScreen::drawPanel(L"正在发牌……");
        FlushBatchDraw();
        Sleep(50);
        Beep(1200, 15);
    }

    // 第三轮：跳过合并，只展示三叠牌、悬浮预览、提示观众卡牌所在堆
    if (skipMerge) {
        ExMessage _msg;
        while (true) {
            int hoverPile = -1;
            while (peekmessage(&_msg, EM_MOUSE)) {
                if (_msg.message == WM_MOUSEMOVE) hoverPile = getHoveredPile(&_msg);
                if (_msg.message == WM_LBUTTONDOWN) { deckState = 0; return true; }
            }
            POINT _pt; GetCursorPos(&_pt); ScreenToClient(GetHWnd(), &_pt);
            ExMessage _cm; _cm.x = _pt.x; _cm.y = _pt.y;
            int cp = getHoveredPile(&_cm); if (cp > 0) hoverPile = cp;

            EasyXGameScreen::drawTableBackground();
            EasyXGameScreen::drawThreePiles(v[0], v[1], v[2], startY);
            int _el = (int)(std::time(nullptr) - startTime);
            EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, _el);

            if (hoverPile > 0) {
                drawPilePreview(v[hoverPile - 1], hoverPile);
            }
            else {
                wchar_t _aud[128];
                swprintf_s(_aud, L"观众选的牌在第%d叠，点击任意位置继续", audiencePile);
                EasyXGameScreen::drawPanel(_aud);
            }
            FlushBatchDraw(); Sleep(16);
        }
        deckState = 0;
        return true;
    }

    // 第1、2轮：玩家按顺序点击三叠牌确定合并顺序
    int clickedCount = 0;
    bool pilesRemaining[3] = { true, true, true };
    int mergeOrder[3] = { 0, 0, 0 };

    while (clickedCount < 3) {
        int hoveredPile = -1;
        bool pauseClicked = false;
        ExMessage msg;
        while (peekmessage(&msg, EM_MOUSE)) {
            if (msg.message == WM_MOUSEMOVE) hoveredPile = getHoveredPile(&msg);
            if (msg.message == WM_LBUTTONDOWN) {
                int bar = EasyXGameScreen::handleStatusBarClick(msg);
                if (bar == 1) pauseClicked = true;
                else if (bar == 2) EasyXGameScreen::toggleHideCards();
                else {
                    int p = getHoveredPile(&msg);
                    if (p > 0 && pilesRemaining[p - 1]) {
                        mergeOrder[clickedCount] = p - 1;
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

        // 每帧实时检测鼠标光标悬浮堆（和原版魔术逻辑一致）
        POINT pt; GetCursorPos(&pt); ScreenToClient(GetHWnd(), &pt);
        ExMessage curMsg; curMsg.x = pt.x; curMsg.y = pt.y;
        int curPile = getHoveredPile(&curMsg);
        if (curPile > 0 && pilesRemaining[curPile - 1]) hoveredPile = curPile;

        EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawThreePiles(
            pilesRemaining[0] ? v[0] : std::vector<Card<Suit, Rank>>(),
            pilesRemaining[1] ? v[1] : std::vector<Card<Suit, Rank>>(),
            pilesRemaining[2] ? v[2] : std::vector<Card<Suit, Rank>>(),
            startY);
        int elapsed = (int)(std::time(nullptr) - startTime);
        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsed);

        if (hoveredPile > 0 && pilesRemaining[hoveredPile - 1]) {
            drawPilePreview(v[hoveredPile - 1], hoveredPile);
        }
        else {
            wchar_t audMsg[128];
            swprintf_s(audMsg, L"观众选的牌在第%d叠，请依次点击三叠牌：第一叠=放顶部，第二叠=中间，第三叠=底部", audiencePile);
            EasyXGameScreen::drawPanel(audMsg);
        }

        FlushBatchDraw();
        Sleep(16);
    }

    // 按玩家选择顺序合并三叠牌
    Deck<Card<Suit, Rank>> merged = piles[mergeOrder[0]] + piles[mergeOrder[1]] + piles[mergeOrder[2]];
    deck = merged;
    deckState = 0;

    std::vector<Card<Suit, Rank>> mergedV;
    for (int i = 0; i < deck.getSize(); ++i) mergedV.push_back(deck.getCard(i));
    EasyXGameScreen::drawTableBackground();
    int elapsed2 = (int)(std::time(nullptr) - startTime);
    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsed2);
    EasyXGameScreen::drawCardGrid(mergedV, 7, EasyXGameScreen::getCardArea().y + 10);
    EasyXGameScreen::drawPanel(L"牌堆合并完成，点击继续……");
    FlushBatchDraw();
    { ExMessage _m; while (true) { peekmessage(&_m, EM_MOUSE); if (_m.message == WM_LBUTTONDOWN) break; Sleep(16); } }

    return true;
}

// 最终环节：让玩家点击观众选中的卡牌，结算对错分数
void EasyXIMMagician::revealCardEasyX() {
    std::vector<Card<Suit, Rank>> initCards;
    for (int i = 0; i < initialDeck.getSize(); ++i)
        initCards.push_back(initialDeck.getCard(i));

    int guess = -1;
    while (guess < 0) {
        ExMessage msg;
        EasyXGameScreen::drawTableBackground();
        int elapsed = (int)(std::time(nullptr) - startTime);
        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsed);
        EasyXGameScreen::drawCardGrid(initCards, 7, EasyXGameScreen::getCardArea().y + 10);
        EasyXGameScreen::drawPanel(L"点击观众选择的那张卡牌（共1-21张）");
        FlushBatchDraw();
        while (peekmessage(&msg, EM_MOUSE)) {
            if (msg.message == WM_LBUTTONDOWN) {
                int bar = EasyXGameScreen::handleStatusBarClick(msg);
                if (bar == 1) {
                    if (handlePauseEasyX((int)(std::time(nullptr) - startTime))) { guess = N; break; }
                    if (exitRequested) return;
                }
                else if (bar == 2) {
                    EasyXGameScreen::toggleHideCards();
                }
                else {
                    int sy = EasyXGameScreen::getCardArea().y + 10;
                    int cols = 7, gapX = 8, gapY = 8;
                    int totalW = cols * (EasyXGameScreen::CARD_W + gapX) - gapX;
                    int startX2 = (WINDOW_WIDTH - totalW) / 2;
                    if (startX2 < 10) startX2 = 10;
                    for (int i = 0; i < N; ++i) {
                        int row = i / cols, col = i % cols;
                        int cx = startX2 + col * (EasyXGameScreen::CARD_W + gapX);
                        int cy = sy + row * (EasyXGameScreen::CARD_H + gapY + 16);
                        if (msg.x >= cx && msg.x <= cx + EasyXGameScreen::CARD_W && msg.y >= cy && msg.y <= cy + EasyXGameScreen::CARD_H) { guess = i; break; }
                    }
                }
            }
        }
        if (guess >= 0 || exitRequested || restartRequested) break;
        Sleep(16);
    }
    if (exitRequested) return;
    if (restartRequested) return;

    guessedCorrectly = (initCards[guess] == chosenCard);
    elapsedSeconds = (int)(std::time(nullptr) - startTime);
    if (guessedCorrectly) { streak++; score += 10; Beep(800, 100); Beep(1200, 100); }
    else { streak = 0; score -= 5; Beep(300, 200); }

    EasyXGameScreen::drawTableBackground();
    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsedSeconds);
    setbkmode(TRANSPARENT);
    if (guessedCorrectly) {
        settextcolor(RGB(100, 220, 100)); settextstyle(32, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
        wchar_t res[128]; swprintf_s(res, L"猜对了！+10分 用时：%d秒", elapsedSeconds); outtextxy(40, 250, res);
    }
    else {
        wchar_t ss[4], rr[4]; bool red;
        EasyXGameScreen::cardToDisplay(chosenCard, ss, rr, red);
        settextcolor(RGB(220, 80, 80)); settextstyle(32, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
        wchar_t res[128]; swprintf_s(res, L"猜错了！-5分 正确卡牌是：%s %s", ss, rr); outtextxy(40, 250, res);
    }
    EasyXGameScreen::drawPanel(L"点击任意位置继续……");
    FlushBatchDraw();
    { ExMessage _m; while (true) { peekmessage(&_m, EM_MOUSE); if (_m.message == WM_LBUTTONDOWN) break; Sleep(16); } }
}

// 魔术主循环流程
void EasyXIMMagician::run() {
    bool playing = true;
    while (playing) {
        // 步骤0：初始化牌堆、重置计时
        if (currentStep == 0) { playCount++; initDeck(); startTime = std::time(nullptr); }

        if (currentStep == 0) {
            std::vector<Card<Suit, Rank>> allCards;
            for (int i = 0; i < deck.getSize(); ++i) allCards.push_back(deck.getCard(i));

            bool waiting = true;
            ExMessage msg;
            while (waiting) {
                while (peekmessage(&msg, EM_MOUSE)) {
                    if (msg.message == WM_LBUTTONDOWN) {
                        int bar = EasyXGameScreen::handleStatusBarClick(msg);
                        if (bar == 1) {
                            const wchar_t* btns[] = { L"继续游戏", L"重新开始", L"保存并退出", L"不保存直接退出" };
                            int c = EasyXGameScreen::waitForButtonChoice(L"游戏已暂停", btns, 4);
                            if (c == 1) { restartRequested = true; waiting = false; break; }
                            if (c >= 2) { exitRequested = true; saveRequested = (c == 2); playing = false; waiting = false; break; }
                        }
                        else if (bar == 2) { EasyXGameScreen::toggleHideCards(); }
                        else { waiting = false; }
                    }
                }
                if (!waiting) break;
                EasyXGameScreen::drawTableBackground();
                int elapsed = (int)(std::time(nullptr) - startTime);
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak, elapsed);
                EasyXGameScreen::drawCardGrid(allCards, 7, EasyXGameScreen::getCardArea().y + 10);
                EasyXGameScreen::drawPanel(L"请观众记住一张卡牌，点击画面开始魔术");
                FlushBatchDraw(); Sleep(16);
            }
            if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            currentStep = 1;
        }

        // 第一轮分堆合并
        if (currentStep <= 1) {
            currentStep = 1;
            if (!doRoundEasyX(1)) { if (exitRequested) { if (saveRequested) saveGameToFile(); playing = false; break; } if (restartRequested) { restartRequested = false; currentStep = 0; continue; } }
            currentStep = 2;
        }
        // 第二轮分堆合并
        if (currentStep <= 2) {
            currentStep = 2;
            if (!doRoundEasyX(2)) { if (exitRequested) { if (saveRequested) saveGameToFile(); playing = false; break; } if (restartRequested) { restartRequested = false; currentStep = 0; continue; } }
            currentStep = 3;
        }
        // 第三轮仅展示不合并，进入猜卡结算
        if (currentStep <= 3) {
            currentStep = 3;
            if (!doRoundEasyX(3, true)) { if (exitRequested) { if (saveRequested) saveGameToFile(); playing = false; break; } if (restartRequested) { restartRequested = false; currentStep = 0; continue; } }
            revealCardEasyX();
            if (exitRequested) { if (saveRequested) saveGameToFile(); playing = false; break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
        }

        // 魔术结束弹窗选项
        const wchar_t* btns[] = { L"再来一局", L"退出" };
        int c = EasyXGameScreen::waitForButtonChoice(guessedCorrectly ? L"太厉害了！再来一局吗？" : L"再尝试一次？", btns, 2);
        if (c == 0) { currentStep = 0; }
        else { playing = false; }
    }
}