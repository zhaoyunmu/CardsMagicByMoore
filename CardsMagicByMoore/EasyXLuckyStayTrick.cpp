#include "EasyXLuckyStayTrick.h"
#include "EasyXUI.h"
#include <ctime>

// 构造函数：初始化父类好运留下魔术逻辑
EasyXLuckyStayTrick::EasyXLuckyStayTrick() : LuckyStayTrick() {}

// 同步半卡标记：标记前8张卡牌里哪些是原始上半卡
void EasyXLuckyStayTrick::syncTop() {
    for (int i = 0; i < deck.getSize() && i < 8; ++i) {
        Card<Suit, Rank> c = deck.getCard(i);
        int seen = 0;
        // 统计该卡牌在前面是否重复出现
        for (int j = 0; j < i; ++j) if (deck.getCard(j) == c) seen++;
        // 仅第一次出现的卡牌标记为原始上半卡
        m_isTop[i] = (seen == 0);
    }
}

// 绘制半张卡牌，通过裁剪区域只显示上半段或下半段
void EasyXLuckyStayTrick::drawHalfAt(int x, int y, int w, int h, const Card<Suit, Rank>& card, bool isTop, bool forceShow) {
    bool hide = EasyXGameScreen::isHideCards() && !forceShow;
    int visibleH = h / 2 - 2;
    if (hide) {
        // 隐藏模式：画半张牌背（保持上下半状态，不改变m_isTop）
        int offset = y + h / 2 + 2;
        HRGN rgn = CreateRectRgn(x, isTop ? y : offset, x + w, isTop ? y + visibleH : offset + visibleH);
        setcliprgn(rgn); DeleteObject(rgn);
        EasyXCardPainter::drawCardBack(x, y, w, h);
        setcliprgn(NULL);
        setlinecolor(RGB(70, 70, 70)); setlinestyle(PS_DASH, 1);
        line(x, y + h / 2, x + w, y + h / 2);
        return;
    }
    wchar_t s[4], r[4]; bool red;
    EasyXGameScreen::cardToDisplay(card, s, r, red);
    if (isTop) {
        HRGN rgn = CreateRectRgn(x, y, x + w, y + visibleH);
        setcliprgn(rgn); DeleteObject(rgn);
    }
    else {
        int offset = y + h / 2 + 2;
        HRGN rgn = CreateRectRgn(x, offset, x + w, offset + visibleH);
        setcliprgn(rgn); DeleteObject(rgn);
    }
    EasyXCardPainter::drawCard(x, y, w, h, s, r, red);
    setcliprgn(NULL);
    setlinecolor(RGB(70, 70, 70)); setlinestyle(PS_DASH, 1);
    line(x, y + h / 2, x + w, y + h / 2);
}

// 横向绘制一整行半卡
void EasyXLuckyStayTrick::drawRow(const std::vector<Card<Suit, Rank>>& cards, int startY) {
    int n = (int)cards.size();
    int totalW = n * (EasyXGameScreen::CARD_W + 8) - 8;
    int startX = (WINDOW_WIDTH - totalW) / 2;
    if (startX < 10) startX = 10;
    for (int i = 0; i < n; ++i)
        drawHalfAt(startX + i * (EasyXGameScreen::CARD_W + 8), startY,
            EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, cards[i], m_isTop[i]);
}

// 将牌堆全部卡牌转为vector容器方便绘制遍历
std::vector<Card<Suit, Rank>> EasyXLuckyStayTrick::deckToVector() {
    std::vector<Card<Suit, Rank>> v;
    for (int i = 0; i < deck.getSize(); ++i) v.push_back(deck.getCard(i));
    return v;
}

// 检测状态栏暂停按钮点击，点击暂停返回true
bool EasyXLuckyStayTrick::checkPauseClick() {
    ExMessage msg;
    while (peekmessage(&msg, EM_MOUSE)) {
        if (msg.message == WM_LBUTTONDOWN) {
            if (EasyXGameScreen::handleStatusBarClick(msg) == 1) return true;
            if (EasyXGameScreen::handleStatusBarClick(msg) == 2) EasyXGameScreen::toggleHideCards();
        }
    }
    return false;
}

// 弹出暂停选择弹窗，处理暂停后的操作
bool EasyXLuckyStayTrick::handlePauseEasyX() {
    const wchar_t* btns[] = { L"继续游戏", L"重新开始", L"保存并退出", L"不保存直接退出" };
    int c = EasyXGameScreen::waitForButtonChoice(L"游戏已暂停", btns, 4); if (c == -2) return false;
    if (c == 1) { restartRequested = true; return true; }
    if (c == 2) { saveRequested = true; exitRequested = true; return true; }
    if (c == 3) { exitRequested = true; return true; }
    return false;
}

// 阻塞等待玩家鼠标左键点击后继续运行
void EasyXLuckyStayTrick::waitClick() {
    ExMessage _m;
    while (true) { peekmessage(&_m, EM_MOUSE); if (_m.message == WM_LBUTTONDOWN) break; Sleep(16); }
}

// 动画：循环将首张卡牌移至牌尾，带动画刷新
void EasyXLuckyStayTrick::animateRotateLeft(int times, int delayMs) {
    for (int t = 0; t < times; ++t) {
               Card<Suit, Rank> first = deck.getCard(0);
        deck.removeFirstCard(); deck.addCard(first);
        int n = deck.getSize();
        bool tmp = m_isTop[0];
        for (int i = 0; i < n - 1; ++i) m_isTop[i] = m_isTop[i + 1];
        m_isTop[n - 1] = tmp;
        auto cards = deckToVector();
        EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
        drawRow(cards, EasyXGameScreen::getCardArea().y + 30);
        wchar_t buf[64]; swprintf_s(buf, L"移动卡牌 %d/%d...", t + 1, times);
        EasyXGameScreen::drawPanel(buf);
        FlushBatchDraw();
        Sleep(delayMs);
    }
}

// 动画：移除首张卡牌，附带飞出屏幕动画
void EasyXLuckyStayTrick::animateRemoveFirst(const wchar_t* label, int delayMs) {
    int n = deck.getSize();
    if (n <= 0) return;
    auto before = deckToVector();
    int startY = EasyXGameScreen::getCardArea().y + 30;
    int tw = n * (EasyXGameScreen::CARD_W + 8) - 8;
    int sx = (WINDOW_WIDTH - tw) / 2; if (sx < 10) sx = 10;
    for (float ft = 0; ft <= 1.0f; ft += 0.15f) {
               EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
        int cx = sx;
        for (int i = 1; i < n; ++i) {
            drawHalfAt(cx, startY, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, before[i], m_isTop[i]);
            cx += EasyXGameScreen::CARD_W + 8;
        }
        float fxx = sx + ft * (WINDOW_WIDTH - sx + 100);
        float fyy = startY - ft * 50;
        drawHalfAt((int)fxx, (int)fyy, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, before[0], m_isTop[0]);
        if (label) EasyXGameScreen::drawPanel(label);
        FlushBatchDraw(); Sleep(delayMs);
    }
    deck.removeFirstCard();
    for (int i = 0; i < deck.getSize(); ++i) m_isTop[i] = m_isTop[i + 1];
    auto remain = deckToVector();
    EasyXGameScreen::drawTableBackground();
    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
    drawRow(remain, startY);
    if (label) EasyXGameScreen::drawPanel(label);
    FlushBatchDraw(); Sleep(300);
}

// 撕裂动画：将4张卡牌对半撕开，生成8张半卡
void EasyXLuckyStayTrick::animateTear(int delayMs) {
    std::vector<Card<Suit, Rank>> halfCards;
    for (int i = 0; i < half.getSize(); ++i) halfCards.push_back(half.getCard(i));
    int startY = EasyXGameScreen::getCardArea().y + 30;
    EasyXGameScreen::drawTableBackground();
    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
    int n4 = (int)halfCards.size();
    int tw4 = n4 * (EasyXGameScreen::CARD_W + 8) - 8;
    int sx4 = (WINDOW_WIDTH - tw4) / 2; if (sx4 < 10) sx4 = 10;
    for (int i = 0; i < n4; ++i) {
        wchar_t s[4], r[4]; bool red;
        EasyXGameScreen::cardToDisplay(halfCards[i], s, r, red);
        EasyXCardPainter::drawCard(sx4 + i * (EasyXGameScreen::CARD_W + 8), startY,
            EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, s, r, red);
    }
    EasyXGameScreen::drawPanel(L"我们随机抽取四张牌，把这四张卡牌对半撕开……");
    FlushBatchDraw(); Sleep(3000);
    auto deckCards = deckToVector();
    for (float ft = 0; ft <= 1.0f; ft += 0.1f) {
               EasyXGameScreen::drawTableBackground();
        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
        for (int i = 0; i < n4; ++i) {
            int cx = sx4 + i * (EasyXGameScreen::CARD_W + 8), cy = startY;
            wchar_t s[4], r[4]; bool red;
            EasyXGameScreen::cardToDisplay(halfCards[i], s, r, red);
            int gap = (int)(ft * 8);
            HRGN tr = CreateRectRgn(cx, cy, cx + EasyXGameScreen::CARD_W, cy + EasyXGameScreen::CARD_H / 2);
            setcliprgn(tr); DeleteObject(tr);
            EasyXCardPainter::drawCard(cx, cy, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, s, r, red);
            setcliprgn(NULL);
            HRGN br = CreateRectRgn(cx, cy + EasyXGameScreen::CARD_H / 2 + gap, cx + EasyXGameScreen::CARD_W, cy + EasyXGameScreen::CARD_H / 2 + gap + EasyXGameScreen::CARD_H / 2);
            setcliprgn(br); DeleteObject(br);
            EasyXCardPainter::drawCard(cx, cy + gap, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, s, r, red);
            setcliprgn(NULL);
            setlinecolor(RGB(60, 60, 60)); setlinestyle(PS_DASH, 1);
            line(cx, cy + EasyXGameScreen::CARD_H / 2 + gap / 2, cx + EasyXGameScreen::CARD_W, cy + EasyXGameScreen::CARD_H / 2 + gap / 2);
        }
        EasyXGameScreen::drawPanel(L"正在将卡牌对半撕开……");
        FlushBatchDraw(); Sleep(delayMs);
    }
    Sleep(1000);
    syncTop();
    EasyXGameScreen::drawTableBackground();
    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
    drawRow(deckCards, startY);
    EasyXGameScreen::drawPanel(L"8张半卡牌已准备完成！");
    FlushBatchDraw(); Sleep(2500);
}

// ---- 魔术主运行流程 ----
void EasyXLuckyStayTrick::run() {
    bool playing = true;
    m_hiddenWasTop = true;
    while (playing) {
        // 步骤0：初始化魔术并执行撕裂卡牌动画
        if (currentStep == 0) { playCount++; initTrick(); }
        if (currentStep == 0) { animateTear(); currentStep = 2; }
        // 检测退出标记
        if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
        // 检测重启标记
        if (restartRequested) { restartRequested = false; currentStep = 0; continue; }

        // 流程阶段：输入名字长度、移牌、插入卡牌、隐藏目标卡牌
        if (currentStep <= 2) {
            currentStep = 2;
            { auto _v = deckToVector(); EasyXGameScreen::drawTableBackground(); EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak); drawRow(_v, EasyXGameScreen::getCardArea().y + 30); FlushBatchDraw(); }
            const wchar_t* nums[] = { L"1",L"2",L"3",L"4",L"5",L"6",L"7",L"8",L"9",L"10" };
            EasyXGameScreen::drawPanel(L"好的！接下来，我们把第一张牌放到牌堆最后，重复......你名字的个数次！");
            FlushBatchDraw(); Sleep(2500);
            int choice = -1; while (choice < 0) { choice = EasyXGameScreen::waitForButtonChoice(L"你的名字有几个字？", nums, 10);
            if (choice == -2)
            { auto _v = deckToVector(); 
            EasyXGameScreen::drawTableBackground(); 
            EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak); drawRow(_v, EasyXGameScreen::getCardArea().y + 30); FlushBatchDraw(); continue; } if (choice == -1) { handlePauseEasyX(); if (exitRequested || restartRequested) break; } }
	            if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
	            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            // draw screen before animation
            { auto _v = deckToVector(); EasyXGameScreen::drawTableBackground(); EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak); drawRow(_v, EasyXGameScreen::getCardArea().y + 30); FlushBatchDraw(); }
            // 提示动画：即将执行移牌操作
            for (int a = 0; a < 30; ++a) { if (checkPauseClick()) { handlePauseEasyX(); if (exitRequested || restartRequested) break; }
                EasyXGameScreen::drawTableBackground();
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                auto tmp = deckToVector();
                drawRow(tmp, EasyXGameScreen::getCardArea().y + 30);
                wchar_t msgN[128]; swprintf_s(msgN, L"把第一张移到末尾，重复 %d 次！", choice + 1);
                EasyXGameScreen::drawPanel(msgN);
                FlushBatchDraw(); Sleep(66);
            }
            animateRotateLeft(choice + 1, 300);
            // 提示动画：准备插入三张卡牌
            for (int a = 0; a < 30; ++a) { if (checkPauseClick()) { handlePauseEasyX(); if (exitRequested || restartRequested) break; }
                EasyXGameScreen::drawTableBackground();
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                auto tmp = deckToVector();
                drawRow(tmp, EasyXGameScreen::getCardArea().y + 30);
                EasyXGameScreen::drawPanel(L"现在将3张卡牌插入牌堆中间……");
                FlushBatchDraw(); Sleep(66);
            }
            // 取出前三张卡牌插入第3张卡牌后方，带动画
            {
                auto before = deckToVector();
                int sy = EasyXGameScreen::getCardArea().y + 30;
                for (float ft = 0; ft <= 1.0f; ft += 0.1f) {
                    EasyXGameScreen::drawTableBackground();
                    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                    int nb = (int)before.size();
                    int tw3 = nb * (EasyXGameScreen::CARD_W + 8) - 8;
                    int sx3 = (WINDOW_WIDTH - tw3) / 2; if (sx3 < 10) sx3 = 10;
                    for (int ii = 0; ii < nb; ++ii) {
                        int cyy = sy + ((ii < 3) ? (int)(-ft * 25) : 0);
                        drawHalfAt(sx3 + ii * (EasyXGameScreen::CARD_W + 8), cyy,
                            EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, before[ii], m_isTop[ii]);
                    }
                    EasyXGameScreen::drawPanel(L"取出顶部三张卡牌……");
                    FlushBatchDraw(); Sleep(60);
                }
                deck.insertFirstNAfterM(3, 3);
                // 同步更新半卡标记数组
                {
                    bool tmp[3]; int sz = deck.getSize();
                    for (int i = 0; i < 3; ++i) tmp[i] = m_isTop[i];
                    for (int i = 3; i <= 6; ++i) m_isTop[i - 3] = m_isTop[i];
                    for (int i = 0; i < 3; ++i) m_isTop[4 + i] = tmp[i];
                }
                auto after = deckToVector();
                for (int pause = 0; pause < 45; ++pause) {
                    EasyXGameScreen::drawTableBackground();
                    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                    drawRow(after, sy);
                    EasyXGameScreen::drawPanel(L"三张卡牌已插入牌堆中间！仔细观察……");
                    FlushBatchDraw(); Sleep(66);
                }
            }
            // 提示动画：即将隐藏目标卡牌
            for (int a = 0; a < 30; ++a) { if (checkPauseClick()) { handlePauseEasyX(); if (exitRequested || restartRequested) break; }
                EasyXGameScreen::drawTableBackground();
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                auto tmp = deckToVector();
                drawRow(tmp, EasyXGameScreen::getCardArea().y + 30);
                EasyXGameScreen::drawPanel(L"接下来隐藏第一张半卡！记住这张卡牌！");
                FlushBatchDraw(); Sleep(66);
            }
            // 隐藏卡牌飞出动画，记录隐藏卡牌信息
            {
                auto before = deckToVector();
                int sy = EasyXGameScreen::getCardArea().y + 30;
                for (float ft = 0; ft <= 1.0f; ft += 0.05f) {
                    EasyXGameScreen::drawTableBackground();
                    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                    int nb = (int)before.size();
                    int tw4 = nb * (EasyXGameScreen::CARD_W + 8) - 8;
                    int sx4 = (WINDOW_WIDTH - tw4) / 2; if (sx4 < 10) sx4 = 10;
                    for (int ii = 1; ii < nb; ++ii)
                        drawHalfAt(sx4 + ii * (EasyXGameScreen::CARD_W + 8), sy,
                            EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, before[ii], m_isTop[ii]);
                    int fx = (int)(sx4 * (1 - ft) + 40 * ft);
                    int fy = (int)(sy * (1 - ft) + (WINDOW_HEIGHT - 130) * ft);
                    drawHalfAt(fx, fy, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, before[0], m_isTop[0]);
                    EasyXGameScreen::drawPanel(L"正在隐藏目标卡牌……");
                    FlushBatchDraw(); Sleep(60);
                }
                hiddenCard = before[0];
                hasHiddenCard = true;
                m_hiddenWasTop= m_isTop[0];
                deck.removeFirstCard();
                for (int i = 0; i < deck.getSize(); ++i) m_isTop[i] = m_isTop[i + 1];
                auto after = deckToVector();
                for (int pause = 0; pause < 30; ++pause) {
                    EasyXGameScreen::drawTableBackground();
                    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                    drawRow(after, sy);
                    drawHalfAt(20, WINDOW_HEIGHT - 130, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, hiddenCard, m_hiddenWasTop);
                    setbkmode(TRANSPARENT); settextcolor(RGB(220, 190, 60)); settextstyle(16, 0, L"Microsoft YaHei", 0, 0, 0, false, false, false);
                    outtextxy(22 + EasyXGameScreen::CARD_W, WINDOW_HEIGHT - 110, L"已隐藏卡牌——记住它！");
                    FlushBatchDraw(); Sleep(66);
                }
            }
            currentStep = 5;
        }
        if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
        if (restartRequested) { restartRequested = false; currentStep = 0; continue; }

        // 流程阶段：选择性别、丢弃卡牌、咒语移牌、筛选至只剩一张卡牌
        if (currentStep <= 5) {
            currentStep = 5;
            for (int a = 0; a < 30; ++a) { if (checkPauseClick()) { handlePauseEasyX(); if (exitRequested || restartRequested) break; }
                EasyXGameScreen::drawTableBackground();
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                auto tmp = deckToVector();
                drawRow(tmp, EasyXGameScreen::getCardArea().y + 30);
                EasyXGameScreen::drawPanel(L"如果你是男生，那么请丢弃第一张牌；如果你是女生，请丢弃前两张牌。请在下方选择：");
                FlushBatchDraw(); Sleep(110);
            }
            const wchar_t* genders[] = { L"男生（丢弃1张）", L"女生（丢弃2张）" };
            int gender = -1;
            while (gender < 0) {
                gender = EasyXGameScreen::waitForButtonChoice(L"选择你的性别：", genders, 2); 
                if (gender == -2)
                { auto _v = deckToVector(); EasyXGameScreen::drawTableBackground(); 
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                drawRow(_v, EasyXGameScreen::getCardArea().y + 30); FlushBatchDraw(); gender = -2; continue; 
                }
                if (gender == -1) { handlePauseEasyX(); if (exitRequested) { if (saveRequested) saveGameToFile(); break; } if (restartRequested || exitRequested) { if (restartRequested) currentStep = 0; break; } if (exitRequested) break; }
            }
            if (restartRequested) {
                restartRequested = false; currentStep = 0; continue; }
            if (exitRequested || gender < 0) { 
                if (exitRequested && saveRequested) saveGameToFile(); break; }
            int discard = (gender == 0) ? 1 : 2;
            for (int i = 0; i < discard; ++i)
                animateRemoveFirst(gender == 0 ? L"男生！丢弃1张卡牌……" : L"女生！丢弃2张卡牌……");
            // 丢弃卡牌后停顿展示
            for (int a = 0; a < 30; ++a) { if (checkPauseClick()) { handlePauseEasyX(); if (exitRequested || restartRequested) break; }
                EasyXGameScreen::drawTableBackground();
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                auto tmp = deckToVector();
                drawRow(tmp, EasyXGameScreen::getCardArea().y + 30);
                EasyXGameScreen::drawPanel(L"好的！接下来，我准备了一个魔法咒语……");
                FlushBatchDraw(); Sleep(66);
            }

            // 咒语提示动画
            for (int a = 0; a < 45; ++a) { if (checkPauseClick()) { handlePauseEasyX(); if (exitRequested || restartRequested) break; }
                EasyXGameScreen::drawTableBackground();
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                auto tmp = deckToVector();
                drawRow(tmp, EasyXGameScreen::getCardArea().y + 30);
                EasyXGameScreen::drawPanel(L"现在默念魔法咒语：BELUCKY！每念一个字母，把第一张移到牌尾……");
                FlushBatchDraw(); Sleep(66);
            }
            // 咒语 BELUCKY 7个字母，逐字母移牌
            {
                int sy6 = EasyXGameScreen::getCardArea().y + 30;
                const wchar_t* spell = L"BELUCKY";
                for (int si = 0; si < 7; ++si) {
                    if (checkPauseClick()) { handlePauseEasyX(); if (exitRequested || restartRequested) break; }
                    Card<Suit, Rank> f6 = deck.getCard(0);
                    deck.removeFirstCard(); deck.addCard(f6);
                    int n6 = deck.getSize();
                    bool t6 = m_isTop[0];
                    for (int i = 0; i < n6 - 1; ++i) m_isTop[i] = m_isTop[i + 1];
                    m_isTop[n6 - 1] = t6;
                    auto c6 = deckToVector();
                    for (int rp = 0; rp < 4; ++rp) {
                        EasyXGameScreen::drawTableBackground();
                        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                        drawRow(c6, sy6);
                        wchar_t msg[64]; swprintf_s(msg, L"BELUCKY - %c（%d/7）", spell[si], si + 1);
                        EasyXGameScreen::drawPanel(msg);
                        FlushBatchDraw(); Sleep(200);
                    }
                }
                auto c6f = deckToVector();
                EasyXGameScreen::drawTableBackground();
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                drawRow(c6f, sy6);
                EasyXGameScreen::drawPanel(L"咒语 BELUCKY 全部念完！");
                FlushBatchDraw(); Sleep(800);
            }
            if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }

            // 最终筛选提示动画
            for (int a = 0; a < 45; ++a) { if (checkPauseClick()) { handlePauseEasyX(); if (exitRequested || restartRequested) break; }
                EasyXGameScreen::drawTableBackground();
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                auto tmp = deckToVector();
                drawRow(tmp, EasyXGameScreen::getCardArea().y + 30);
                EasyXGameScreen::drawPanel(L"让我们来进行最后的祈福！");
                FlushBatchDraw(); Sleep(66);
            }
            for (int a = 0; a < 45; ++a) {
                if (checkPauseClick()) { handlePauseEasyX(); if (exitRequested || restartRequested) break; }
                EasyXGameScreen::drawTableBackground();
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                auto tmp = deckToVector();
                drawRow(tmp, EasyXGameScreen::getCardArea().y + 30);
                EasyXGameScreen::drawPanel(L"当说到“烦恼丢出去”，我们将第一张牌丢出去；当说到“好运留下来”时，把第一张牌放到最后面！来跟我念：");
                FlushBatchDraw(); Sleep(100);
            }
            // 循环筛选卡牌，直至只剩一张
            {
                int sy7 = EasyXGameScreen::getCardArea().y + 30;
                while (deck.getSize() > 1) {
                    if (checkPauseClick()) { handlePauseEasyX(); if (exitRequested || restartRequested) break; }
                    Card<Suit, Rank> f7 = deck.getCard(0);
                    deck.removeFirstCard(); deck.addCard(f7);
                    int n7 = deck.getSize();
                    bool t7 = m_isTop[0];
                    for (int i = 0; i < n7 - 1; ++i) m_isTop[i] = m_isTop[i + 1];
                    m_isTop[n7 - 1] = t7;
                    auto c7 = deckToVector();
                    for (int rp = 0; rp < 4; ++rp) {
                        EasyXGameScreen::drawTableBackground();
                        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                        drawRow(c7, sy7);
                        EasyXGameScreen::drawPanel(L"好运留下来！");
                        FlushBatchDraw(); Sleep(200);
                    }
                    if (deck.getSize() <= 1) break;
                    auto b7 = deckToVector();
                    deck.removeFirstCard();
                    for (int i = 0; i < deck.getSize(); ++i) m_isTop[i] = m_isTop[i + 1];
                    auto a7 = deckToVector();
                    for (float ft = 0; ft <= 1.0f; ft += 0.12f) {
                        EasyXGameScreen::drawTableBackground();
                        EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                        int tw7 = (int)a7.size() * (EasyXGameScreen::CARD_W + 8) - 8;
                        int sx7 = (WINDOW_WIDTH - tw7) / 2; if (sx7 < 10) sx7 = 10;
                        for (int ii = 0; ii < (int)a7.size(); ++ii)
                            drawHalfAt(sx7 + ii * (EasyXGameScreen::CARD_W + 8), sy7,
                                EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, a7[ii], m_isTop[ii]);
                        float fxx = (sx7 - 20) * (1 - ft) + (-100) * ft;
                        float fyy = sy7 * (1 - ft) + (sy7 - 50) * ft;
                        drawHalfAt((int)fxx, (int)fyy, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, b7[0], m_isTop[0]);
                        EasyXGameScreen::drawPanel(L"烦恼丢出去！");
                        FlushBatchDraw(); Sleep(120);
                    }
                }
                auto f7 = deckToVector();
                for (int rp = 0; rp < 20; ++rp) {
                    EasyXGameScreen::drawTableBackground();
                    EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                    drawRow(f7, sy7);
                    EasyXGameScreen::drawPanel(L"牌堆仅剩最后一张卡牌！");
                    FlushBatchDraw(); Sleep(66);
                }
            }

            // 判断卡牌是否匹配，结算分数
            if (exitRequested) { if (saveRequested) saveGameToFile(); break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            auto final = deckToVector();
            bool correct = (hasHiddenCard && final.size() > 0 && final[0] == hiddenCard);
            if (correct) { streak++; score += 10; Beep(800, 100); Beep(1200, 100); }
            else { streak = 0; score -= 5; Beep(300, 200); }
            int sy_final = EasyXGameScreen::getCardArea().y + 40;
            int cx1 = WINDOW_WIDTH / 2 - EasyXGameScreen::CARD_W - 20;
            int cx2 = WINDOW_WIDTH / 2 + 20;
            for (int rv = 0; rv < 60; ++rv) {
                EasyXGameScreen::drawTableBackground();
                EasyXGameScreen::drawStatusBar(std::wstring(playerName.begin(), playerName.end()).c_str(), score, streak);
                drawHalfAt(cx1, sy_final, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, hiddenCard, m_hiddenWasTop, true);
                Card<Suit, Rank> lc = final.size() > 0 ? final[0] : hiddenCard;
                drawHalfAt(cx2, sy_final, EasyXGameScreen::CARD_W, EasyXGameScreen::CARD_H, lc, final.size() > 0 ? m_isTop[0] : true, true);
                setbkmode(TRANSPARENT);
                if (rv < 30) {
                    settextcolor(RGB(200, 200, 200)); settextstyle(24, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
                    outtextxy(WINDOW_WIDTH / 2 - 120, sy_final + EasyXGameScreen::CARD_H + 20, L"已隐藏卡牌  vs  最后剩余卡牌");
                }
                else {
                    wchar_t ss[4], rr[4]; bool red;
                    EasyXGameScreen::cardToDisplay(hiddenCard, ss, rr, red);
                    int fw = 120, fh = 168;
                    int fcx = (WINDOW_WIDTH - fw) / 2;
                    int fcy = sy_final - 15;
                    EasyXCardPainter::drawCard(fcx, fcy, fw, fh, ss, rr, red);
                    if (correct) {
                        settextcolor(RGB(100, 220, 100)); settextstyle(28, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
                        wchar_t res[128]; swprintf_s(res, L"匹配成功！+10分（当前分数：%d，连胜：%d）", score, streak);
                        outtextxy(40, fcy + fh + 15, res);
                    }
                    else {
                        settextcolor(RGB(220, 80, 80)); settextstyle(28, 0, L"Microsoft YaHei", 0, 0, 0, true, false, false);
                        wchar_t res[128]; swprintf_s(res, L"匹配失败……-5分（当前分数：%d）", score);
                        outtextxy(40, fcy + fh + 15, res);
                    }
                }
                FlushBatchDraw(); Sleep(33);
            }
            const wchar_t* btns[] = { L"再来一局", L"退出" };
            int c = EasyXGameScreen::waitForButtonChoice(correct ? L"太神奇了！再来一局吗？" : L"再试一次？", btns, 2);
            if (c == 0) { currentStep = 0; hasHiddenCard = false; }
            else { playing = false; }
        }
    }
}

bool EasyXLuckyStayTrick::saveGame(GameState& state) const {
    LuckyStayTrick::saveGame(state);
    int enc = 0;
    for (int i = 0; i < 8; ++i) if (m_isTop[i]) enc |= (1 << i);
    if (m_hiddenWasTop) enc |= 0x100;
    state.shuffleCount = enc;
    return true;
}
bool EasyXLuckyStayTrick::loadGame(const GameState& state) {
    LuckyStayTrick::loadGame(state);
    int enc = state.shuffleCount;
    for (int i = 0; i < 8; ++i) m_isTop[i] = (enc & (1 << i)) != 0;
    m_hiddenWasTop = (enc & 0x100) != 0;
    return true;
}