#include "EasyXUI.h"

// ==================== 按钮绘制实现 ====================
// 绘制圆角按钮，自动区分 显示/隐藏、启用/禁用、鼠标悬浮三种状态
void Button::draw(bool hovered) const {
    if (!visible) return;
    // 按钮底色：禁用统一灰色；启用则悬浮/常态切换颜色
    COLORREF bg = enabled ? (hovered ? hoverColor : bgColor) : RGB(100, 100, 100);
    // 边框高亮：鼠标悬浮时金边突出
    COLORREF border = enabled ? (hovered ? RGB(220, 190, 60) : RGB(80, 80, 80)) : RGB(80, 80, 80);

    setfillcolor(bg);
    setlinecolor(border);
    setlinestyle(PS_SOLID, 2);
    solidroundrect(x, y, x + w, y + h, 8, 8); // 填充圆角矩形
    roundrect(x, y, x + w, y + h, 8, 8);      // 描边框

    // 居中绘制按钮文字，透明背景融入桌面，微软雅黑24号
    setbkmode(TRANSPARENT);
    settextcolor(textColor);
    settextstyle(24, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
    int tw = textwidth(text.c_str());
    int th = textheight(text.c_str());
    outtextxy(x + (w - tw) / 2, y + (h - th) / 2, text.c_str());
}

// ==================== 按钮点击检测 ====================
bool Button::contains(int mx, int my) const {
    return mx >= x && mx <= x + w && my >= y && my <= y + h;
}

// ==================== 卡牌静态绘制工具类实现 ====================
// 绘制单张正面卡牌：四角点数花色、中间大花色，红黑花色自动区分文字颜色
void EasyXCardPainter::drawCard(int x, int y, int w, int h,
    const std::wstring& suitStr, const std::wstring& rankStr, bool isRed) {
    COLORREF color = isRed ? CARD_RED : CARD_BLACK;

    // 白色卡牌底板+灰色细边框
    setfillcolor(CARD_BG);
    setlinecolor(CARD_BORDER);
    setlinestyle(PS_SOLID, 1);
    solidroundrect(x, y, x + w, y + h, 6, 6);
    roundrect(x, y, x + w, y + h, 6, 6);

    // 左上点数、左上小花色
    settextcolor(color);
    settextstyle(14, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    outtextxy(x + 4, y + 3, rankStr.c_str());
    settextstyle(12, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    outtextxy(x + 4, y + 19, suitStr.c_str());

    // 卡牌中央放大花色
    settextstyle(28, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    int sw = textwidth(suitStr.c_str());
    int sh = textheight(suitStr.c_str());
    outtextxy(x + (w - sw) / 2, y + (h - sh) / 2, suitStr.c_str());

    // 右下角倒置点数、倒置小花色，对称布局
    settextstyle(14, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    int rw = textwidth(rankStr.c_str());
    outtextxy(x + w - rw - 4, y + h - 22, rankStr.c_str());
    settextstyle(12, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    int sw2 = textwidth(suitStr.c_str());
    outtextxy(x + w - sw2 - 4, y + h - 36, suitStr.c_str());
}

// 卡牌背面：深蓝底色+红色菱形花纹，用于未翻开的牌
void EasyXCardPainter::drawCardBack(int x, int y, int w, int h) {
    setfillcolor(RGB(25, 50, 120));
    setlinecolor(RGB(60, 90, 160));
    solidroundrect(x, y, x + w, y + h, 6, 6);
    roundrect(x, y, x + w, y + h, 6, 6);
    // 绘制菱形装饰
    setlinecolor(RGB(180, 50, 50));
    int cx = x + w / 2, cy = y + h / 2;
    int rx = w / 4, ry = h / 4;
    line(cx - rx, cy, cx, cy - ry);
    line(cx, cy - ry, cx + rx, cy);
    line(cx + rx, cy, cx, cy + ry);
    line(cx, cy + ry, cx - rx, cy);
    solidcircle(cx, cy, 4);
}

// 空白卡槽：虚线边框，用来占位表示空位置
void EasyXCardPainter::drawEmptySlot(int x, int y, int w, int h) {
    setfillcolor(RGB(30, 120, 65));
    setlinecolor(RGB(40, 140, 75));
    setlinestyle(PS_DASH, 1);
    roundrect(x, y, x + w, y + h, 6, 6);
}

// 批量横向绘制一排卡牌，自动计算每张X坐标，统一间距
void EasyXCardPainter::drawCardRow(
    const std::vector<std::pair<std::wstring, std::wstring>>& cards,
    const std::vector<bool>& isRed,
    int startX, int startY, int cardW, int cardH, int spacing) {
    for (int i = 0; i < (int)cards.size(); ++i) {
        int cx = startX + i * (cardW + spacing);
        drawCard(cx, startY, cardW, cardH, cards[i].first, cards[i].second,
            i < isRed.size() ? isRed[i] : false);
    }
}

// ==================== UI主框架类实现 ====================
EasyXUI::EasyXUI() {
    playerName = L"玩家";
}

// 析构自动关闭图形窗口，释放资源
EasyXUI::~EasyXUI() {
    closegraph();
}

// 初始化图形窗口、开启批量绘图、设置窗口标题、加载主菜单按钮
void EasyXUI::init() {
    initgraph(WINDOW_WIDTH, WINDOW_HEIGHT);
    BeginBatchDraw(); // 批量绘图防画面闪烁
    SetWindowText(GetHWnd(), _T("卡牌魔术模拟系统 — Cards Magic By Moore"));
    setbkmode(TRANSPARENT); // 文字背景透明，融入桌面底色
    buildMenuButtons();
    currentState = UIState::MENU;
}

// ==================== 全局通用绘制工具（所有页面共用） ====================
// 渐变赌桌绿色背景，四周深色边框
void EasyXUI::drawBackground() {
    // 逐行绘制纵向渐变
    for (int y = 0; y < WINDOW_HEIGHT; ++y) {
        float t = (float)y / WINDOW_HEIGHT;
        int r = (int)((COLOR_FELT_DARK & 0xFF) * (1 - t) + (COLOR_FELT_LIGHT & 0xFF) * t);
        int g = (int)(((COLOR_FELT_DARK >> 8) & 0xFF) * (1 - t) + ((COLOR_FELT_LIGHT >> 8) & 0xFF) * t);
        int b = (int)(((COLOR_FELT_DARK >> 16) & 0xFF) * (1 - t) + ((COLOR_FELT_LIGHT >> 16) & 0xFF) * t);
        setlinecolor(RGB(r, g, b));
        line(0, y, WINDOW_WIDTH, y);
    }
    // 四边深色装饰边框
    setfillcolor(COLOR_FELT_EDGE);
    solidrectangle(0, 0, WINDOW_WIDTH, 3);
    solidrectangle(0, WINDOW_HEIGHT - 3, WINDOW_WIDTH, WINDOW_HEIGHT);
    solidrectangle(0, 0, 3, WINDOW_HEIGHT);
    solidrectangle(WINDOW_WIDTH - 3, 0, WINDOW_WIDTH, WINDOW_WIDTH);
}

// 页面顶部大标题，下方附带花色装饰 ♠ ♥ ♦ ♣
void EasyXUI::drawTitle(const std::wstring& title, int y) {
    settextcolor(TEXT_GOLD);
    settextstyle(46, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    int tw = textwidth(title.c_str());
    outtextxy((WINDOW_WIDTH - tw) / 2, y, title.c_str());
    settextstyle(26, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    settextcolor(TEXT_GOLD);
    outtextxy((WINDOW_WIDTH - 180) / 2, y + 55, _T("♠ ♥ ♦ ♣"));
}

// 顶部状态栏，用于提示文字
void EasyXUI::drawStatusBar(const std::wstring& text) {
    setfillcolor(RGB(15, 80, 40));
    solidrectangle(0, 0, WINDOW_WIDTH, 35);
    setbkmode(TRANSPARENT);
    settextcolor(TEXT_WHITE);
    settextstyle(20, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
    outtextxy(10, 8, text.c_str());
}

// ==================== 状态查询与修改 ====================
bool EasyXUI::isRunning() const { return running; }
UIState EasyXUI::getState() const { return currentState; }
void EasyXUI::setState(UIState s) { currentState = s; }
void EasyXUI::setPlayerName(const std::wstring& name) { playerName = name; }

// ==================== 各页面按钮批量创建函数 ====================
// 主菜单6个按钮，两列布局
void EasyXUI::buildMenuButtons() {
    buttons.clear();
    int bw = 250, bh = 50;
    int col1 = (WINDOW_WIDTH / 2) - bw - 15;
    int col2 = (WINDOW_WIDTH / 2) + 15;
    int startY = 200;
    int gap = 15;
    // 依次添加：新游戏、读存档、排行榜、切换玩家、清空数据、退出
    buttons.emplace_back(col1, startY, bw, bh, _T("1. 新游戏"));
    buttons.emplace_back(col2, startY, bw, bh, _T("2. 读取存档"));
    buttons.emplace_back(col1, startY + bh + gap, bw, bh, _T("3. 排行榜"));
    buttons.emplace_back(col2, startY + bh + gap, bw, bh, _T("4. 切换玩家"));
    buttons.emplace_back(col1, startY + (bh + gap) * 2, bw, bh, _T("5. 清空数据"));
    buttons.emplace_back(col2, startY + (bh + gap) * 2, bw, bh, _T("6. 退出程序"));
    // 统一主按钮蓝灰色调
    for (auto& b : buttons) {
        b.bgColor = RGB(40, 70, 100);
        b.hoverColor = RGB(60, 100, 140);
    }
}

// 魔术选择页按钮：5种魔术+红色返回按钮
void EasyXUI::buildTrickSelectButtons() {
    buttons.clear();
    int bw = 160, bh = 90;
    int startX = (WINDOW_WIDTH - bw * 3 - 30) / 2;
    int startY = 200;
    int gap = 15;
    buttons.emplace_back(startX, startY, bw, bh, _T("15张牌魔术"));
    buttons.emplace_back(startX + bw + gap, startY, bw, bh, _T("21张牌魔术"));
    buttons.emplace_back(startX + (bw + gap) * 2, startY, bw, bh, _T("27张牌魔术"));
    buttons.emplace_back(startX, startY + bh + gap, bw, bh, _T("好运留下魔术"));
    buttons.emplace_back(startX + bw + gap, startY + bh + gap, bw, bh, _T("我是魔术师"));
    buttons.emplace_back(startX + (bw + gap) * 2, startY + bh + gap, 160, 50, _T("返回"));
    // 魔术按钮蓝色，返回按钮红色区分
    for (int i = 0; i < 5; ++i) {
        buttons[i].bgColor = RGB(40, 70, 100);
        buttons[i].hoverColor = RGB(60, 100, 140);
    }
    buttons[5].bgColor = RGB(100, 50, 50);
    buttons[5].hoverColor = RGB(140, 70, 70);
}

// 排行榜入口：5个魔术分类按钮 + 底部返回主菜单按钮
void EasyXUI::buildLeaderboardButtons() {
    buttons.clear();
    int bw = 150, bh = 40;
    int startX = (WINDOW_WIDTH - bw * 5 - 60) / 2;
    int startY = 100;
    int gap = 15;
    std::wstring labels[] = { _T("15张"), _T("21张"), _T("27张"), _T("好运留下"), _T("魔术师") };
    for (int i = 0; i < 5; ++i) {
        buttons.emplace_back(startX + i * (bw + gap), startY, bw, bh, labels[i]);
        buttons[i].bgColor = RGB(40, 70, 100);
        buttons[i].hoverColor = RGB(60, 100, 140);
    }
    buttons.emplace_back(WINDOW_WIDTH / 2 - 80, WINDOW_HEIGHT - 80, 160, 50, _T("返回主菜单"));
    buttons[5].bgColor = RGB(100, 50, 50);
    buttons[5].hoverColor = RGB(140, 70, 70);
}

// ==================== 各页面渲染绘制函数 ====================
// 主菜单页面：背景+标题+副标题+当前玩家文字+全部按钮
void EasyXUI::drawMenu() {
    drawBackground();
    drawTitle(_T("卡牌魔术模拟系统"), 80);
    setbkmode(TRANSPARENT);
    settextcolor(RGB(180, 200, 180));
    settextstyle(18, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
    std::wstring sub = _T("★ Cards Magic By Moore ★");
    int sw = textwidth(sub.c_str());
    outtextxy((WINDOW_WIDTH - sw) / 2, 155, sub.c_str());
    // 右下角显示当前登录玩家
    std::wstring playerText = _T("当前玩家: ") + playerName;
    settextcolor(RGB(180, 220, 180));
    outtextxy(WINDOW_WIDTH - 200, WINDOW_HEIGHT - 30, playerText.c_str());
    // 获取鼠标坐标，传给按钮判断悬浮状态
    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(GetHWnd(), &pt);
    for (auto& b : buttons) {
        b.draw(b.contains(pt.x, pt.y));
    }
}

// 魔术选择页面：仅背景+标题+按钮
void EasyXUI::drawTrickSelect() {
    drawBackground();
    drawTitle(_T("选择一种魔术"), 60);
    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(GetHWnd(), &pt);
    for (auto& b : buttons) {
        b.draw(b.contains(pt.x, pt.y));
    }
}

// 排行榜选择页：提示文字+分类按钮
void EasyXUI::drawLeaderboard() {
    drawBackground();
    drawTitle(_T("排行榜"), 50);
    settextcolor(TEXT_WHITE);
    settextstyle(20, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
    std::wstring hint = _T("请选择要查看的魔术排行榜");
    int hw = textwidth(hint.c_str());
    outtextxy((WINDOW_WIDTH - hw) / 2, 160, hint.c_str());
    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(GetHWnd(), &pt);
    for (auto& b : buttons) {
        b.draw(b.contains(pt.x, pt.y));
    }
}

// 单魔术排行榜详情（仅占位文字，业务逻辑待补充）
void EasyXUI::drawLeaderboardTrick() {
    drawBackground();
    settextcolor(TEXT_GOLD);
    settextstyle(28, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    std::wstring title = _T("排行榜 — 待实现");
    int tw = textwidth(title.c_str());
    outtextxy((WINDOW_WIDTH - tw) / 2, 60, title.c_str());
}

// 剩余页面仅绘制背景，内容未开发
void EasyXUI::drawPlayerStats() { drawBackground(); }
void EasyXUI::drawDeleteConfirm() { drawBackground(); }
void EasyXUI::drawGameOver() { drawBackground(); }

// ==================== 鼠标点击事件分发处理 ====================
// 主菜单点击逻辑：点击不同按钮切换对应UI状态、重建对应页面按钮
void EasyXUI::handleMenuMouse(const ExMessage& msg) {
    if (msg.message != WM_LBUTTONDOWN) return;
    for (size_t i = 0; i < buttons.size(); ++i) {
        if (!buttons[i].visible || !buttons[i].enabled) continue;
        if (buttons[i].contains(msg.x, msg.y)) {
            switch (i) {
            case 0: setState(UIState::SELECT_TRICK); buildTrickSelectButtons(); break;
            case 1: setState(UIState::PLAYER_STATS); break;
            case 2: setState(UIState::LEADERBOARD); buildLeaderboardButtons(); break;
            case 3: /*切换玩家功能占位*/ break;
            case 4: setState(UIState::DELETE_CONFIRM); break;
            case 5: running = false; break; // 关闭主循环，退出程序
            }
            break;
        }
    }
}

// 魔术选择页：前5个按钮进入对局，最后一个返回主菜单
void EasyXUI::handleTrickSelectMouse(const ExMessage& msg) {
    if (msg.message != WM_LBUTTONDOWN) return;
    for (size_t i = 0; i < buttons.size(); ++i) {
        if (!buttons[i].visible || !buttons[i].enabled) continue;
        if (buttons[i].contains(msg.x, msg.y)) {
            if (i < 5) setState(UIState::PLAYING);
            else { setState(UIState::MENU); buildMenuButtons(); }
            break;
        }
    }
}

// 排行榜入口：点击分类进入详情，底部按钮返回主菜单
void EasyXUI::handleLeaderboardMouse(const ExMessage& msg) {
    if (msg.message != WM_LBUTTONDOWN) return;
    for (size_t i = 0; i < buttons.size(); ++i) {
        if (!buttons[i].visible || !buttons[i].enabled) continue;
        if (buttons[i].contains(msg.x, msg.y)) {
            if (i < 5) setState(UIState::LEADERBOARD_TRICK);
            else { setState(UIState::MENU); buildMenuButtons(); }
            break;
        }
    }
}

// 以下未完善页面：任意点击直接返回上级/主菜单
void EasyXUI::handleLeaderboardTrickMouse(const ExMessage& msg) {
    if (msg.message == WM_LBUTTONDOWN) { setState(UIState::LEADERBOARD); buildLeaderboardButtons(); }
}
void EasyXUI::handlePlayerStatsMouse(const ExMessage& msg) {
    if (msg.message == WM_LBUTTONDOWN) { setState(UIState::MENU); buildMenuButtons(); }
}
void EasyXUI::handleDeleteConfirmMouse(const ExMessage& msg) {
    if (msg.message == WM_LBUTTONDOWN) { setState(UIState::MENU); buildMenuButtons(); }
}
void EasyXUI::handleGameOverMouse(const ExMessage& msg) {
    if (msg.message == WM_LBUTTONDOWN) { setState(UIState::MENU); buildMenuButtons(); }
}

// ==================== 全局事件、渲染、主循环核心 ====================
// 消息处理：循环取出所有鼠标消息，根据当前页面分发给对应鼠标处理函数
void EasyXUI::handleEvents() {
    ExMessage msg;
    while (peekmessage(&msg, EM_MOUSE)) {
        switch (currentState) {
        case UIState::MENU:               handleMenuMouse(msg); break;
        case UIState::SELECT_TRICK:       handleTrickSelectMouse(msg); break;
        case UIState::LEADERBOARD:        handleLeaderboardMouse(msg); break;
        case UIState::LEADERBOARD_TRICK:  handleLeaderboardTrickMouse(msg); break;
        case UIState::PLAYER_STATS:       handlePlayerStatsMouse(msg); break;
        case UIState::DELETE_CONFIRM:     handleDeleteConfirmMouse(msg); break;
        case UIState::GAME_OVER:          handleGameOverMouse(msg); break;
        default: break;
        }
    }
}

// 统一渲染入口：清屏 + 根据页面状态调用对应绘制函数 + 刷新批量绘图缓冲区
void EasyXUI::draw() {
    cleardevice();
    switch (currentState) {
    case UIState::MENU:               drawMenu(); break;
    case UIState::SELECT_TRICK:       drawTrickSelect(); break;
    case UIState::LEADERBOARD:        drawLeaderboard(); break;
    case UIState::LEADERBOARD_TRICK:  drawLeaderboardTrick(); break;
    case UIState::PLAYER_STATS:       drawPlayerStats(); break;
    case UIState::DELETE_CONFIRM:     drawDeleteConfirm(); break;
    case UIState::GAME_OVER:          drawGameOver(); break;
    default: drawBackground(); break;
    }
    FlushBatchDraw();
}

// 图形主循环：事件处理→渲染画面→延时16ms锁60帧，running=false时退出
void EasyXUI::runMainLoop() {
    while (running) {
        handleEvents();
        draw();
        Sleep(16);
    }
}