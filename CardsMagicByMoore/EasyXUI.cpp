#include "EasyXUI.h"
#include "EasyXClassicTrick.h"
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

static void playButtonSound() {
    Beep(1000, 20);
}

// 前向声明编码转换辅助函数
static std::string ws2s(const std::wstring& ws);
static std::wstring s2ws(const std::string& s);

// 静态成员定义
const wchar_t* EasyXUI::TRICK_LABELS[5] = {
    L"15张牌魔术", L"21张牌魔术", L"27张牌魔术",
    L"好运留下魔术", L"我是魔术师魔术"
};
const char* EasyXUI::TRICK_TYPES[5] = {
    "15_Card_Trick", "21_Card_Trick", "27_Card_Trick",
    "Lucky_Stay_Trick", "Magician_Trick"
};
const wchar_t* EasyXUI::TRICK_SUITS[5] = {
    L"♠", L"♥", L"♦", L"♣", L"★"
};
const wchar_t* EasyXUI::TRICK_DESCS[5] = {
    L"从15张牌中记住一张，经过3轮发牌和筛选，\n魔术师能精准找出它！",
    L"经典21张牌魔术，3轮筛选锁定你的牌，\n效果令人惊叹！",
    L"进阶版本！27张牌通过3轮筛选，\n更复杂的排列带来更神奇的效果！",
    L"7步趣味筛选，每步念出「好运留下来」，\n最后剩的那张就是你选的牌！",
    L"计时挑战模式！电脑选一张牌，\n你需要在3轮发牌后猜出它是什么！"
};
const int EasyXUI::TRICK_CARD_COUNTS[5] = { 15, 21, 27, 21, 21 };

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
// 绘制单张正面卡牌：中央大花色+左上角点数，红黑花色自动区分文字颜色
void EasyXCardPainter::drawCard(int x, int y, int w, int h,
    const std::wstring& suitStr, const std::wstring& rankStr, bool isRed) {
    COLORREF color = isRed ? CARD_RED : CARD_BLACK;

    // 白色卡牌底板+灰色细边框
    setfillcolor(CARD_BG);
    setlinecolor(CARD_BORDER);
    setlinestyle(PS_SOLID, 1);
    solidroundrect(x, y, x + w, y + h, 6, 6);
    roundrect(x, y, x + w, y + h, 6, 6);

    // 中央大花色（唯一花色展示）
    settextcolor(color);
    int suitSize = (w < 50) ? 20 : (w < 70) ? 28 : 38;
    settextstyle(suitSize, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    int sw = textwidth(suitStr.c_str());
    int sh = textheight(suitStr.c_str());
    outtextxy(x + (w - sw) / 2, y + (h - sh) / 2 - 6, suitStr.c_str());

    // 左上角点数 + 右下角倒置点数
    if (w >= 50) {
        int rankSize = suitSize / 2;
        settextstyle(rankSize, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
        outtextxy(x + 4, y + 3, rankStr.c_str());
        // 右下角倒置180度（靠右下角边缘）
        settextstyle(rankSize, 0, _T("微软雅黑"), 1800, 1800, 0, true, false, false);
        int rw = textwidth(rankStr.c_str());
        outtextxy(x + w - 5, y + h - 5, rankStr.c_str());
    }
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

// ==================== 辅助函数：绘制半透明遮罩 ====================
static void drawOverlay() {
    // 半透明遮罩效果：深色半透明覆盖层
    setfillcolor(RGB(20, 20, 30));
    solidrectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
}

// ==================== Dialog 模态对话框实现 ====================

Dialog::Dialog(const std::wstring& title, const std::wstring& message,
               const std::vector<std::wstring>& buttons)
    : m_title(title), m_message(message), m_buttons(buttons) {
    m_x = (WINDOW_WIDTH - W) / 2;
    m_y = (WINDOW_HEIGHT - H) / 2;
}

void Dialog::draw() {
    // 遮罩
    drawOverlay();

    // 白色面板 + 阴影
    setfillcolor(RGB(245, 245, 240));
    setlinecolor(RGB(180, 180, 175));
    setlinestyle(PS_SOLID, 2);
    solidroundrect(m_x, m_y, m_x + W, m_y + H, 12, 12);
    roundrect(m_x, m_y, m_x + W, m_y + H, 12, 12);

    // 顶部标题栏
    setfillcolor(RGB(50, 70, 100));
    solidroundrect(m_x, m_y, m_x + W, m_y + 40, 12, 12);
    // 覆盖底部直角
    solidrectangle(m_x + 1, m_y + 30, m_x + W - 1, m_y + 40);
    setbkmode(TRANSPARENT);
    settextcolor(RGB(240, 240, 240));
    settextstyle(20, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    int tw = textwidth(m_title.c_str());
    outtextxy(m_x + (W - tw) / 2, m_y + 10, m_title.c_str());

    // 消息文字（自动换行）
    settextcolor(RGB(40, 40, 40));
    settextstyle(18, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
    int textY = m_y + 60;
    // 简单换行：按空格分割
    std::wstring line;
    for (wchar_t ch : m_message) {
        if (ch == L'\n') {
            outtextxy(m_x + 30, textY, line.c_str());
            textY += 26;
            line.clear();
        }
        else {
            std::wstring test = line + ch;
            if (textwidth(test.c_str()) > W - 60) {
                outtextxy(m_x + 30, textY, line.c_str());
                textY += 26;
                line = ch;
            }
            else {
                line += ch;
            }
        }
    }
    if (!line.empty())
        outtextxy(m_x + 30, textY, line.c_str());

    // 底部按钮
    int btnW = (std::min)(120, (W - 40) / (int)m_buttons.size() - 10);
    int btnH = 36;
    int totalBtnW = (int)m_buttons.size() * (btnW + 10) - 10;
    int btnStartX = m_x + (W - totalBtnW) / 2;
    int btnY = m_y + H - 55;

    for (size_t i = 0; i < m_buttons.size(); ++i) {
        int bx = btnStartX + (int)i * (btnW + 10);
        bool hover = ((int)i == m_hoverBtn);

        COLORREF bg = hover ? RGB(70, 100, 140) : RGB(55, 75, 100);
        setfillcolor(bg);
        setlinecolor(RGB(100, 130, 170));
        solidroundrect(bx, btnY, bx + btnW, btnY + btnH, 6, 6);
        roundrect(bx, btnY, bx + btnW, btnY + btnH, 6, 6);

        settextcolor(RGB(240, 240, 240));
        settextstyle(18, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
        int bw = textwidth(m_buttons[i].c_str());
        outtextxy(bx + (btnW - bw) / 2, btnY + (btnH - 22) / 2, m_buttons[i].c_str());
    }
}

void Dialog::handleMouse(const ExMessage& msg) {
    if (msg.message == WM_MOUSEMOVE) {
        int btnW = (std::min)(120, (W - 40) / (int)m_buttons.size() - 10);
        int btnH = 36;
        int totalBtnW = (int)m_buttons.size() * (btnW + 10) - 10;
        int btnStartX = m_x + (W - totalBtnW) / 2;
        int btnY = m_y + H - 55;

        m_hoverBtn = -1;
        for (size_t i = 0; i < m_buttons.size(); ++i) {
            int bx = btnStartX + (int)i * (btnW + 10);
            if (msg.x >= bx && msg.x <= bx + btnW && msg.y >= btnY && msg.y <= btnY + btnH) {
                m_hoverBtn = (int)i;
                break;
            }
        }
    }
    else if (msg.message == WM_LBUTTONDOWN) {
        int btnW = (std::min)(120, (W - 40) / (int)m_buttons.size() - 10);
        int btnH = 36;
        int totalBtnW = (int)m_buttons.size() * (btnW + 10) - 10;
        int btnStartX = m_x + (W - totalBtnW) / 2;
        int btnY = m_y + H - 55;

        for (size_t i = 0; i < m_buttons.size(); ++i) {
            int bx = btnStartX + (int)i * (btnW + 10);
            if (msg.x >= bx && msg.x <= bx + btnW && msg.y >= btnY && msg.y <= btnY + btnH) {
                switch (i) {
                case 0: m_result = (m_buttons.size() == 1) ? Result::OK : Result::YES; break;
                case 1: m_result = Result::NO; break;
                case 2: m_result = Result::CANCEL; break;
                default: m_result = Result::OK; break;
                }
                break;
            }
        }
    }
}

Dialog::Result Dialog::show() {
    m_result = Result::NONE;
    ExMessage msg;
    while (m_result == Result::NONE) {
        while (peekmessage(&msg, EM_MOUSE)) {
            handleMouse(msg);
        }
        // 绘制：保留背景 + 对话框
        draw();
        FlushBatchDraw();
        Sleep(16);
    }
    return m_result;
}

// ==================== InputDialog 模态输入框实现 ====================

InputDialog::InputDialog(const std::wstring& title, const std::wstring& prompt)
    : m_title(title), m_prompt(prompt) {
    m_x = (WINDOW_WIDTH - W) / 2;
    m_y = (WINDOW_HEIGHT - H) / 2;
}

void InputDialog::updateCursorVisibility() {
    static DWORD lastToggle = GetTickCount();
    DWORD now = GetTickCount();
    if (now - lastToggle > 500) {
        m_showCursor = !m_showCursor;
        lastToggle = now;
    }
}

std::wstring InputDialog::show(const std::wstring& defaultText) {
    m_text = defaultText;
    m_cursorPos = (int)m_text.length();
    m_confirmed = false;
    m_cancelled = false;
    ExMessage msg;

    while (!m_confirmed && !m_cancelled) {
        while (peekmessage(&msg, EM_MOUSE | EM_KEY)) {
            if (msg.message == WM_CHAR) {
                handleChar((wchar_t)msg.ch);
            }
            else if (msg.message == WM_KEYDOWN) {
                switch (msg.vkcode) {
                case VK_BACK:
                    if (m_cursorPos > 0) {
                        m_text.erase(m_cursorPos - 1, 1);
                        m_cursorPos--;
                    }
                    break;
                case VK_DELETE:
                    if (m_cursorPos < (int)m_text.length())
                        m_text.erase(m_cursorPos, 1);
                    break;
                case VK_LEFT:
                    if (m_cursorPos > 0) m_cursorPos--;
                    break;
                case VK_RIGHT:
                    if (m_cursorPos < (int)m_text.length()) m_cursorPos++;
                    break;
                case VK_HOME:
                    m_cursorPos = 0;
                    break;
                case VK_END:
                    m_cursorPos = (int)m_text.length();
                    break;
                case VK_RETURN:
                    m_confirmed = true;
                    break;
                case VK_ESCAPE:
                    m_cancelled = true;
                    break;
                }
            }
            else if (msg.message == WM_LBUTTONDOWN) {
                handleMouse(msg);
            }
        }

        updateCursorVisibility();
        draw();
        FlushBatchDraw();
        Sleep(16);
    }

    return m_cancelled ? L"" : m_text;
}

void InputDialog::handleChar(wchar_t ch) {
    // 只接受可打印字符
    if (ch >= 32 && ch != 127) {
        m_text.insert(m_cursorPos, 1, ch);
        m_cursorPos++;
    }
}

void InputDialog::draw() {
    drawOverlay();

    // 面板
    setfillcolor(RGB(245, 245, 240));
    setlinecolor(RGB(180, 180, 175));
    setlinestyle(PS_SOLID, 2);
    solidroundrect(m_x, m_y, m_x + W, m_y + H, 12, 12);
    roundrect(m_x, m_y, m_x + W, m_y + H, 12, 12);

    // 标题栏
    setfillcolor(RGB(50, 70, 100));
    solidroundrect(m_x, m_y, m_x + W, m_y + 40, 12, 12);
    solidrectangle(m_x + 1, m_y + 30, m_x + W - 1, m_y + 40);
    setbkmode(TRANSPARENT);
    settextcolor(RGB(240, 240, 240));
    settextstyle(20, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    int tw = textwidth(m_title.c_str());
    outtextxy(m_x + (W - tw) / 2, m_y + 10, m_title.c_str());

    // 提示文字
    settextcolor(RGB(60, 60, 60));
    settextstyle(16, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
    outtextxy(m_x + 30, m_y + 55, m_prompt.c_str());

    // 输入框背景
    int inputY = m_y + 85;
    setfillcolor(RGB(255, 255, 255));
    setlinecolor(RGB(150, 150, 150));
    solidroundrect(m_x + 30, inputY, m_x + W - 30, inputY + 40, 4, 4);
    roundrect(m_x + 30, inputY, m_x + W - 30, inputY + 40, 4, 4);

    // 输入文本
    settextcolor(RGB(30, 30, 30));
    settextstyle(20, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
    int textX = m_x + 38;
    int textY2 = inputY + 8;
    // 如果文字超出输入框，滚动显示
    int inputW = W - 60 - 16;
    std::wstring displayText = m_text;
    int textW = textwidth(displayText.c_str());
    int offset = 0;
    while (textW > inputW && offset < (int)m_text.length()) {
        offset++;
        displayText = m_text.substr(offset);
        textW = textwidth(displayText.c_str());
    }
    outtextxy(textX, textY2, displayText.c_str());

    // 光标
    if (m_showCursor) {
        int cursorOffset = textwidth(displayText.substr(0, m_cursorPos - offset).c_str());
        setlinecolor(RGB(40, 40, 40));
        setlinestyle(PS_SOLID, 2);
        line(textX + cursorOffset, textY2 + 2, textX + cursorOffset, textY2 + 22);
    }

    // 确定/取消按钮
    int btnW = 100, btnH = 36;
    int btnY2 = m_y + H - 55;
    int okX = m_x + W / 2 - btnW - 6;
    int cancelX = m_x + W / 2 + 6;

    auto drawBtn = [&](int bx, const std::wstring& label, COLORREF bg) {
        setfillcolor(bg);
        setlinecolor(RGB(100, 130, 170));
        solidroundrect(bx, btnY2, bx + btnW, btnY2 + btnH, 6, 6);
        roundrect(bx, btnY2, bx + btnW, btnY2 + btnH, 6, 6);
        settextcolor(RGB(240, 240, 240));
        settextstyle(18, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
        outtextxy(bx + (btnW - textwidth(label.c_str())) / 2, btnY2 + (btnH - 22) / 2, label.c_str());
    };

    drawBtn(okX, _T("确定"), RGB(55, 75, 100));
    drawBtn(cancelX, _T("取消"), RGB(100, 60, 60));
}

void InputDialog::handleMouse(const ExMessage& msg) {
    if (msg.message != WM_LBUTTONDOWN) return;
    int btnW = 100, btnH = 36;
    int btnY2 = m_y + H - 55;
    int okX = m_x + W / 2 - btnW - 6;
    int cancelX = m_x + W / 2 + 6;

    if (msg.x >= okX && msg.x <= okX + btnW && msg.y >= btnY2 && msg.y <= btnY2 + btnH)
        m_confirmed = true;
    if (msg.x >= cancelX && msg.x <= cancelX + btnW && msg.y >= btnY2 && msg.y <= btnY2 + btnH)
        m_cancelled = true;

    // 点击输入框设置光标
    int inputY = m_y + 85;
    if (msg.y >= inputY && msg.y <= inputY + 40 && msg.x >= m_x + 30 && msg.x <= m_x + W - 30) {
        int clickX = msg.x - (m_x + 38);
        m_cursorPos = (int)m_text.length();
        for (int i = 0; i <= (int)m_text.length(); ++i) {
            if (textwidth(m_text.substr(0, i).c_str()) >= clickX) {
                m_cursorPos = i;
                break;
            }
        }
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
    SetWindowText(GetHWnd(), _T("卡牌魔术模拟系统 — Cards Magic By Moore"));
    setbkmode(TRANSPARENT);

    // prompt for player name at first launch
    wchar_t nameBuf[64] = {};
    InputBox(nameBuf, 64, L"Please enter your name:", L"Welcome to Cards Magic By Moore",
        L"Player", 0, 0, false);
    if (nameBuf[0]) playerName = nameBuf;

    BeginBatchDraw();
    refreshSaveData();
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
    setbkmode(TRANSPARENT);
    settextcolor(TEXT_GOLD);
    settextstyle(48, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    int tw = textwidth(title.c_str());
    outtextxy((WINDOW_WIDTH - tw) / 2, y, title.c_str());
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
void EasyXUI::refreshSaveData() { saveMgr.loadFromFile(); }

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

// 魔术选择页按钮：5张信息卡片+底部返回按钮
void EasyXUI::buildTrickSelectButtons() {
    buttons.clear();
    int bw = 280, bh = 120;
    int startX = (WINDOW_WIDTH - bw * 2 - 25) / 2;
    int startY = 125;
    int gapX = 25, gapY = 15;
    // 2列布局：前4个占2列2行，第5个独占一行居中
    buttons.emplace_back(startX, startY, bw, bh, _T(""));
    buttons.emplace_back(startX + bw + gapX, startY, bw, bh, _T(""));
    buttons.emplace_back(startX, startY + bh + gapY, bw, bh, _T(""));
    buttons.emplace_back(startX + bw + gapX, startY + bh + gapY, bw, bh, _T(""));
    buttons.emplace_back(WINDOW_WIDTH / 2 - bw / 2, startY + (bh + gapY) * 2, bw, bh, _T(""));
    // 返回按钮
    buttons.emplace_back(WINDOW_WIDTH / 2 - 90, WINDOW_HEIGHT - 55, 180, 45, _T("返回主菜单"));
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

// 排行榜详情页：保留5个类型按钮 + 返回主菜单
void EasyXUI::buildLeaderboardTrickButtons() {
    buttons.clear();
    int bw = 155, bh = 46;
    int startX = (WINDOW_WIDTH - bw * 5 - 70) / 2;
    int startY = 82;
    int gap = 17;
    std::wstring labels[] = { _T("15张"), _T("21张"), _T("27张"), _T("好运留下"), _T("魔术师") };
    for (int i = 0; i < 5; ++i) {
        buttons.emplace_back(startX + i * (bw + gap), startY, bw, bh, labels[i]);
        // selected trick stays highlighted
        if (i == m_leaderboardTrick) {
            buttons[i].bgColor = RGB(60, 95, 130);
            buttons[i].hoverColor = RGB(70, 110, 150);
        } else {
            buttons[i].bgColor = RGB(40, 70, 100);
            buttons[i].hoverColor = RGB(60, 100, 140);
        }
    }
    buttons.emplace_back(WINDOW_WIDTH / 2 - 80, WINDOW_HEIGHT - 55, 160, 45, _T("返回主菜单"));
    buttons[5].bgColor = RGB(100, 50, 50);
    buttons[5].hoverColor = RGB(140, 70, 70);
}

// 玩家数据页按钮：仅一个返回按钮
void EasyXUI::buildPlayerStatsButtons() {
    buttons.clear();
    int cardY = 150;
    int cardH = 72;
    int cardGap = 10;
    int cardX = 40;
    int cardW = WINDOW_WIDTH - 80;
    // 5 trick cards as clickable entries
    for (int i = 0; i < 5; ++i) {
        buttons.emplace_back(cardX, cardY + i * (cardH + cardGap), cardW, cardH, L"");
        buttons[i].bgColor = RGB(45, 75, 100);
        buttons[i].hoverColor = RGB(60, 95, 130);
    }
    // back button
    buttons.emplace_back(WINDOW_WIDTH / 2 - 80, WINDOW_HEIGHT - 60, 160, 50, _T("返回主菜单"));
    buttons[5].bgColor = RGB(100, 50, 50);
    buttons[5].hoverColor = RGB(140, 70, 70);
}

// ==================== 各页面渲染绘制函数 ====================
// 主菜单页面：背景+标题+副标题+当前玩家文字+全部按钮
void EasyXUI::drawMenu() {
    drawBackground();
    // 四角花色装饰
    setbkmode(TRANSPARENT);
    settextcolor(RGB(160, 130, 40));
    settextstyle(36, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    outtextxy(15, 10, _T("♠"));
    outtextxy(WINDOW_WIDTH - 55, 10, _T("♥"));
    outtextxy(15, WINDOW_HEIGHT - 55, _T("♦"));
    outtextxy(WINDOW_WIDTH - 55, WINDOW_HEIGHT - 55, _T("♣"));

    drawTitle(_T("卡牌魔术模拟系统"), 80);
    settextcolor(RGB(180, 200, 180));
    settextstyle(20, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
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
    // 四角花色装饰
    setbkmode(TRANSPARENT);
    settextcolor(RGB(160, 130, 40));
    settextstyle(36, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    outtextxy(15, 10, _T("♠"));
    outtextxy(WINDOW_WIDTH - 55, 10, _T("♥"));
    outtextxy(15, WINDOW_HEIGHT - 55, _T("♦"));
    outtextxy(WINDOW_WIDTH - 55, WINDOW_HEIGHT - 55, _T("♣"));

    drawTitle(_T("选择一种魔术"), 35);

    // 副标题
    settextcolor(RGB(160, 190, 160));
    settextstyle(20, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
    std::wstring hint = _T("选择一个魔术开始游戏");
    int hw = textwidth(hint.c_str());
    outtextxy((WINDOW_WIDTH - hw) / 2, 100, hint.c_str());

    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(GetHWnd(), &pt);

    int hovered = -1;
    for (int i = 0; i < 5; ++i) {
        const Button& btn = buttons[i];
        bool isHover = btn.contains(pt.x, pt.y);
        if (isHover) hovered = i;

        // 绘制魔术卡片
        COLORREF cardBg = isHover ? RGB(55, 85, 120) : RGB(40, 65, 90);
        COLORREF border = isHover ? RGB(220, 190, 60) : RGB(60, 85, 115);

        setfillcolor(cardBg);
        setlinecolor(border);
        setlinestyle(PS_SOLID, isHover ? 3 : 1);
        solidroundrect(btn.x, btn.y, btn.x + btn.w, btn.y + btn.h, 12, 12);
        roundrect(btn.x, btn.y, btn.x + btn.w, btn.y + btn.h, 12, 12);

        // 左侧花色大图标
        settextcolor(RGB(200, 170, 80));
        settextstyle(42, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
        outtextxy(btn.x + 15, btn.y + 32, TRICK_SUITS[i]);

        // 魔术名称（加大）
        settextcolor(RGB(235, 235, 230));
        settextstyle(24, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
        outtextxy(btn.x + 68, btn.y + 18, TRICK_LABELS[i]);

        // 卡牌张数标签（加大）
        std::wstring countStr = std::to_wstring(TRICK_CARD_COUNTS[i]) + L"张牌";
        settextcolor(RGB(160, 190, 160));
        settextstyle(17, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
        outtextxy(btn.x + 68, btn.y + 56, countStr.c_str());

        // 简短描述（加大）
        std::wstring descLine;
        switch (i) {
        case 0: descLine = L"3轮筛选 · 找出你的牌"; break;
        case 1: descLine = L"经典魔术 · 3轮筛选"; break;
        case 2: descLine = L"进阶版 · 3轮筛选"; break;
        case 3: descLine = L"7步筛选 · 好运留下"; break;
        case 4: descLine = L"计时挑战 · 猜电脑的牌"; break;
        }
        settextcolor(RGB(180, 200, 180));
        settextstyle(16, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
        outtextxy(btn.x + 68, btn.y + 82, descLine.c_str());
    }

    // 底部返回按钮
    if ((int)buttons.size() > 5) {
        buttons[5].draw(buttons[5].contains(pt.x, pt.y));
    }

    // ---- 悬停详情面板（加大） ----
    if (hovered >= 0 && hovered < 5) {
        int infoX = 40;
        int infoY = WINDOW_HEIGHT - 130;
        int infoW = WINDOW_WIDTH - 80;
        int infoH = 110;

        setfillcolor(RGB(25, 55, 75));
        setlinecolor(RGB(60, 90, 120));
        setlinestyle(PS_SOLID, 2);
        solidroundrect(infoX, infoY, infoX + infoW, infoY + infoH, 10, 10);
        roundrect(infoX, infoY, infoX + infoW, infoY + infoH, 10, 10);

        // 标题（加大）
        settextcolor(TEXT_GOLD);
        settextstyle(22, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
        outtextxy(infoX + 20, infoY + 12, TRICK_LABELS[hovered]);

        // 描述（加大）
        settextcolor(RGB(200, 220, 200));
        settextstyle(18, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
        std::wstring desc = TRICK_DESCS[hovered];
        size_t newlinePos = desc.find(L'\n');
        if (newlinePos != std::wstring::npos) {
            outtextxy(infoX + 20, infoY + 45, desc.substr(0, newlinePos).c_str());
            outtextxy(infoX + 20, infoY + 75, desc.substr(newlinePos + 1).c_str());
        }
        else {
            outtextxy(infoX + 20, infoY + 55, desc.c_str());
        }
    }
}

// 排行榜选择页：提示文字+分类按钮
void EasyXUI::drawLeaderboard() {
    drawBackground();
    setbkmode(TRANSPARENT);
    settextcolor(RGB(160, 130, 40));
    settextstyle(36, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    outtextxy(15, 10, _T("♠"));
    outtextxy(WINDOW_WIDTH - 55, 10, _T("♥"));
    outtextxy(15, WINDOW_HEIGHT - 55, _T("♦"));
    outtextxy(WINDOW_WIDTH - 55, WINDOW_HEIGHT - 55, _T("♣"));

    drawTitle(_T("Leaderboard"), 50);
    settextcolor(RGB(180, 200, 180));
    settextstyle(18, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
    std::wstring hint = _T("Select a trick to view rankings");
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
    setbkmode(TRANSPARENT);

    // draw the trick type buttons at top
    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(GetHWnd(), &pt);
    for (int i = 0; i < 5 && i < (int)buttons.size(); ++i) {
        bool hovered = buttons[i].contains(pt.x, pt.y);
        bool selected = (i == m_leaderboardTrick);
        // always show selected trick highlighted regardless of hover
        COLORREF bg = selected ? RGB(60, 95, 130) : (hovered ? RGB(60, 100, 140) : RGB(40, 70, 100));
        COLORREF border = selected ? RGB(220, 190, 60) : (hovered ? RGB(160, 150, 100) : RGB(60, 85, 115));
        setfillcolor(bg);
        setlinecolor(border);
        setlinestyle(PS_SOLID, selected ? 2 : 1);
        solidroundrect(buttons[i].x, buttons[i].y, buttons[i].x + buttons[i].w, buttons[i].y + buttons[i].h, 6, 6);
        roundrect(buttons[i].x, buttons[i].y, buttons[i].x + buttons[i].w, buttons[i].y + buttons[i].h, 6, 6);
        settextcolor(selected ? RGB(255, 220, 100) : (hovered ? RGB(220, 220, 220) : RGB(200, 200, 200)));
        settextstyle(selected ? 20 : 18, 0, _T("微软雅黑"), 0, 0, 0, selected ? true : false, false, false);
        int tw = textwidth(buttons[i].text.c_str());
        outtextxy(buttons[i].x + (buttons[i].w - tw) / 2, buttons[i].y + 10, buttons[i].text.c_str());
    }

    // title
    std::wstring title = std::wstring(TRICK_LABELS[m_leaderboardTrick]) + L" - Leaderboard";
    settextcolor(TEXT_GOLD);
    settextstyle(32, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    int tw = textwidth(title.c_str());
    outtextxy((WINDOW_WIDTH - tw) / 2, 140, title.c_str());

    // get records
    refreshSaveData();
    std::vector<MagicRecord> recs = saveMgr.getRecordsByTrickType(TRICK_TYPES[m_leaderboardTrick]);

    // sort by score descending, then streak
    std::sort(recs.begin(), recs.end(), [](const MagicRecord& a, const MagicRecord& b) {
        if (a.totalScore != b.totalScore) return a.totalScore > b.totalScore;
        return a.streak > b.streak;
    });

    // column headers - centered layout
    int colX[] = { 80, 270, 420, 550, 700 };
    int rowH = 48;
    int startY = 188;

    settextcolor(RGB(200, 180, 100));
    settextstyle(22, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    const wchar_t* headers[] = { L"Rank", L"Player", L"Score", L"Played", L"Best Streak" };
    for (int c = 0; c < 5; ++c) {
        outtextxy(colX[c], startY, headers[c]);
    }
    // header underline
    setlinecolor(RGB(60, 90, 120));
    setlinestyle(PS_SOLID, 1);
    line(60, startY + 34, WINDOW_WIDTH - 60, startY + 34);

    // data rows (top 10)
    int n = (std::min)((int)recs.size(), 10);
    for (int r = 0; r < n; ++r) {
        int y = startY + 46 + r * rowH;
        // alternate row background
        if (r % 2 == 0) {
            setfillcolor(RGB(30, 55, 75));
            solidrectangle(60, y - 4, WINDOW_WIDTH - 60, y + rowH - 4);
        }
        // highlight top 3
        COLORREF rankColor = (r == 0) ? RGB(255, 200, 50) : (r == 1) ? RGB(200, 200, 200) : (r == 2) ? RGB(180, 140, 80) : TEXT_WHITE;
        settextcolor(rankColor);
        settextstyle(r < 3 ? 22 : 20, 0, _T("微软雅黑"), 0, 0, 0, r < 3 ? true : false, false, false);
        // rank
        std::wstring rankStr = (r < 3) ? std::wstring(L"#") + std::to_wstring(r + 1) : std::to_wstring(r + 1);
        outtextxy(colX[0], y, rankStr.c_str());
        // player name - extract from key
        std::string key = recs[r].typeName;
        size_t us = key.find('_');
        std::string pName = (us != std::string::npos) ? key.substr(0, us) : key;
        outtextxy(colX[1], y, s2ws(pName).c_str());
        // score
        outtextxy(colX[2], y, (std::to_wstring(recs[r].totalScore)).c_str());
        // play count
        outtextxy(colX[3], y, (std::to_wstring(recs[r].playCount)).c_str());
        // streak
        outtextxy(colX[4], y, (std::to_wstring(recs[r].streak)).c_str());
    }

    if (recs.empty()) {
        settextcolor(RGB(150, 170, 150));
        settextstyle(22, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
        outtextxy(80, startY + 60, L"No records yet. Play some games first!");
    }

    // draw back button
    if (buttons.size() > 5) {
        buttons[5].draw(buttons[5].contains(pt.x, pt.y));
    }
}

// 剩余页面仅绘制背景，内容未开发
void EasyXUI::drawPlayerStats() {
    drawBackground();
    // 四角花色装饰
    setbkmode(TRANSPARENT);
    settextcolor(RGB(160, 130, 40));
    settextstyle(36, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    outtextxy(15, 10, _T("♠"));
    outtextxy(WINDOW_WIDTH - 55, 10, _T("♥"));
    outtextxy(15, WINDOW_HEIGHT - 55, _T("♦"));
    outtextxy(WINDOW_WIDTH - 55, WINDOW_HEIGHT - 55, _T("♣"));

    drawTitle(_T("玩家数据"), 40);

    std::wstring playerInfo = _T("当前玩家: ") + playerName;
    settextcolor(TEXT_GOLD);
    settextstyle(26, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
    outtextxy(40, 100, playerInfo.c_str());

    // 刷新存档数据
    refreshSaveData();

    // 绘制每个魔术的统计卡片（使用buttons实现悬停高亮）
    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(GetHWnd(), &pt);

    for (int i = 0; i < 5; ++i) {
        std::string key = ws2s(playerName) + "_" + TRICK_TYPES[i];
        const MagicRecord* rec = saveMgr.find(key);
        int plays = rec ? rec->playCount : 0;
        int score = rec ? rec->totalScore : 0;
        int streak = rec ? rec->streak : 0;

        // 检查是否有进度存档
        GameState st;
        bool hasSave = st.loadStatus() && st.playerName == ws2s(playerName) && st.trickType == TRICK_TYPES[i];
        int totalRounds = (TRICK_TYPES[i] == "Lucky_Stay_Trick") ? 7 : 3;

        // 用按钮样式绘制卡片
        bool hovered = buttons[i].contains(pt.x, pt.y);
        buttons[i].draw(hovered);

        // 魔术名称
        setbkmode(TRANSPARENT);
        settextcolor(RGB(220, 220, 220));
        settextstyle(22, 0, _T("微软雅黑"), 0, 0, 0, true, false, false);
        outtextxy(buttons[i].x + 18, buttons[i].y + 10, TRICK_LABELS[i]);

        // 点击提示
        if (hovered) {
            settextcolor(RGB(220, 190, 60));
            settextstyle(14, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
            outtextxy(buttons[i].x + buttons[i].w - 100, buttons[i].y + 12,
                hasSave ? L"Click to resume" : L"Click to play");
        }

        bool hasData = (plays > 0 || hasSave);
        if (hasData) {
            settextcolor(RGB(180, 200, 180));
            settextstyle(18, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
            std::wstring stats = _T("Played ") + std::to_wstring(plays)
                + _T("  |  Score ") + std::to_wstring(score)
                + _T("  |  Best streak ") + std::to_wstring(streak);
            outtextxy(buttons[i].x + 18, buttons[i].y + 40, stats.c_str());

            if (hasSave) {
                std::wstring saveInfo = std::to_wstring(st.currentRound)
                    + L"/" + std::to_wstring(totalRounds) + L" rounds saved";
                settextcolor(RGB(200, 180, 100));
                int sw = textwidth(saveInfo.c_str());
                outtextxy(buttons[i].x + buttons[i].w - sw - 15, buttons[i].y + 42, saveInfo.c_str());
            }
        }
        else {
            settextcolor(RGB(130, 150, 130));
            settextstyle(18, 0, _T("微软雅黑"), 0, 0, 0, false, false, false);
            outtextxy(buttons[i].x + 18, buttons[i].y + 40, _T("No records yet"));
        }
    }

    // 绘制返回按钮（第6个button）
    if (buttons.size() > 5) {
        buttons[5].draw(buttons[5].contains(pt.x, pt.y));
    }
}

// ==================== 辅助函数：std::string <-> std::wstring ====================
static std::string ws2s(const std::wstring& ws) {
    if (ws.empty()) return "";
    int len = WideCharToMultiByte(CP_ACP, 0, ws.c_str(), (int)ws.size(), NULL, 0, NULL, NULL);
    std::string s(len, 0);
    WideCharToMultiByte(CP_ACP, 0, ws.c_str(), (int)ws.size(), &s[0], len, NULL, NULL);
    return s;
}

static std::wstring s2ws(const std::string& s) {
    if (s.empty()) return L"";
    int len = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), NULL, 0);
    std::wstring ws(len, 0);
    MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), &ws[0], len);
    return ws;
}
void EasyXUI::drawDeleteConfirm() { drawBackground(); }
void EasyXUI::drawGameOver() { drawBackground(); }

// ==================== 游戏界面 ====================
void EasyXUI::drawGameScreen() {
    EasyXGameScreen::drawTableBackground();
    EasyXGameScreen::drawStatusBar(playerName.c_str(), 0, 0);
    EasyXGameScreen::drawPanel(L"请从主菜单选择一个魔术开始游戏");
}

void EasyXUI::handleGameMouse(const ExMessage& msg) {
    // 游戏由魔术子类的阻塞式 run() 管理事件循环，
    // 这个 handler 仅在待机时使用
}

// ==================== 鼠标点击事件分发处理 ====================
// 主菜单点击逻辑：点击不同按钮切换对应UI状态、重建对应页面按钮
void EasyXUI::handleMenuMouse(const ExMessage& msg) {
    if (msg.message != WM_LBUTTONDOWN) return;
    for (size_t i = 0; i < buttons.size(); ++i) {
        if (!buttons[i].visible || !buttons[i].enabled) continue;
        if (buttons[i].contains(msg.x, msg.y)) {
            switch (i) {
            case 0: // 新游戏
                loadSaveOnNextGame = false;
                std::remove("status.dat");
                setState(UIState::SELECT_TRICK);
                buildTrickSelectButtons();
                break;

            case 1: // 读取存档
                loadSaveOnNextGame = true;
                refreshSaveData();
                setState(UIState::PLAYER_STATS);
                buildPlayerStatsButtons();
                break;

            case 2: // 排行榜 - 直接进入15张牌排行榜
                m_leaderboardTrick = 0;
                setState(UIState::LEADERBOARD_TRICK);
                buildLeaderboardTrickButtons();
                break;

            case 3: { // 切换玩家
                wchar_t nameBuf[64] = {};
                wcscpy_s(nameBuf, playerName.c_str());
                if (InputBox(nameBuf, 64, L"Please enter new player name:",
                    L"Switch Player", playerName.c_str(), 300, 150, false)) {
                    playerName = nameBuf;
                }
                break;
            }

            case 4: { // 清空数据
                Dialog dlg(L"确认清空",
                    L"确定要清空玩家 \"" + playerName + L"\" 的所有数据吗？\n此操作不可恢复！",
                    { L"确定清空", L"取消" });
                if (dlg.show() == Dialog::Result::YES) {
                    // 实际清空操作
                    refreshSaveData();
                    std::string prefix = ws2s(playerName) + "_";
                    saveMgr.removeByPrefix(prefix);
                    saveMgr.saveToFile();

                    // 删除该玩家的进度存档
                    GameState st;
                    if (st.loadStatus() && st.playerName == ws2s(playerName)) {
                        std::remove("status.dat");
                    }

                    Dialog ok(L"提示", L"玩家 \"" + playerName + L"\" 的所有数据已清空。", { L"确定" });
                    ok.show();
                }
                break;
            }

            case 5: { // 退出程序
                Dialog dlg(L"退出确认", L"确定要退出程序吗？", { L"确定退出", L"取消" });
                if (dlg.show() == Dialog::Result::YES) {
                    running = false;
                }
                break;
            }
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
            if (i < 5) {
                // 启动对应魔术
                setState(UIState::PLAYING);

                // 构造魔术对象
                int cParams[4][3] = {
                    {15, 7, 5}, {21, 10, 7}, {27, 13, 9}, {21, 10, 7}
                };
                MagicTrick* trick = nullptr;
                if (i < 3)
                    trick = new EasyXClassicTrick(cParams[i][0], cParams[i][1], cParams[i][2], TRICK_TYPES[i]);
                else if (i == 3)
                    trick = new EasyXLuckyStayTrick();
                else
                    trick = new EasyXIMMagician();

                // 设置玩家信息
                trick->setPlayerName(ws2s(playerName));

                // 读取历史记录
                refreshSaveData();
                std::string key = ws2s(playerName) + "_" + TRICK_TYPES[i];
                const MagicRecord* rec = saveMgr.find(key);
                if (rec) {
                    trick->setScore(rec->totalScore);
                    trick->setPlayCount(rec->playCount);
                    trick->setStreak(rec->streak);
                }

                // 检查是否有进度存档（仅 读取存档 路径加载）
                GameState savedState;
                if (loadSaveOnNextGame && savedState.loadStatus() &&
                    savedState.playerName == ws2s(playerName) &&
                    savedState.trickType == TRICK_TYPES[i]) {
                    trick->loadGame(savedState);
                }
                loadSaveOnNextGame = false;

                // 运行游戏（阻塞，内建事件循环）
                trick->run();

                // 保存结果
                int finalScore = trick->getScore();
                int finalPlays = trick->getPlayCount();
                int finalStreak = trick->getStreak();
                refreshSaveData();
                saveMgr.addOrUpdate(key, finalScore, finalPlays, finalStreak, -1);
                saveMgr.saveToFile();

                // 清理：正常结束（非保存退出）删除存档
                if (!trick->isSaveRequested()) {
                    std::remove("status.dat");
                }
                delete trick;

                // 回到菜单
                setState(UIState::MENU);
                buildMenuButtons();
            }
            else {
                setState(UIState::MENU);
                buildMenuButtons();
            }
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
            if (i < 5) { m_leaderboardTrick = (int)i; setState(UIState::LEADERBOARD_TRICK); buildLeaderboardTrickButtons(); }
            else { setState(UIState::MENU); buildMenuButtons(); }
            break;
        }
    }
}

// 以下未完善页面：任意点击直接返回上级/主菜单
void EasyXUI::handleLeaderboardTrickMouse(const ExMessage& msg) {
    if (msg.message != WM_LBUTTONDOWN) return;
    for (size_t i = 0; i < buttons.size(); ++i) {
        if (!buttons[i].visible || !buttons[i].enabled) continue;
        if (buttons[i].contains(msg.x, msg.y)) {
            if (i < 5) {
                // switch to another trick's leaderboard
                m_leaderboardTrick = (int)i;
                buildLeaderboardTrickButtons();
            } else {
                // back to main menu
                setState(UIState::MENU);
                buildMenuButtons();
            }
            break;
        }
    }
}
void EasyXUI::handlePlayerStatsMouse(const ExMessage& msg) {
    if (msg.message != WM_LBUTTONDOWN) return;
    for (size_t idx = 0; idx < buttons.size(); ++idx) {
        if (!buttons[idx].visible || !buttons[idx].enabled) continue;
        if (buttons[idx].contains(msg.x, msg.y)) {
            if (idx < 5) {
                // clicked a trick card -> launch that game
                setState(UIState::PLAYING);
                int cParams[4][3] = {
                    {15, 7, 5}, {21, 10, 7}, {27, 13, 9}, {21, 10, 7}
                };
                MagicTrick* trick = nullptr;
                if (idx < 3)
                    trick = new EasyXClassicTrick(cParams[idx][0], cParams[idx][1], cParams[idx][2], TRICK_TYPES[idx]);
                else if (idx == 3)
                    trick = new EasyXLuckyStayTrick();
                else
                    trick = new EasyXIMMagician();
                trick->setPlayerName(ws2s(playerName));

                refreshSaveData();
                std::string key = ws2s(playerName) + "_" + TRICK_TYPES[idx];
                const MagicRecord* rec = saveMgr.find(key);
                if (rec) {
                    trick->setScore(rec->totalScore);
                    trick->setPlayCount(rec->playCount);
                    trick->setStreak(rec->streak);
                }

                // load saved progress if exists
                GameState savedState;
                if (savedState.loadStatus() && savedState.playerName == ws2s(playerName) &&
                    savedState.trickType == TRICK_TYPES[idx]) {
                    trick->loadGame(savedState);
                }

                trick->run();

                // save results
                int finalScore = trick->getScore();
                int finalPlays = trick->getPlayCount();
                int finalStreak = trick->getStreak();
                refreshSaveData();
                saveMgr.addOrUpdate(key, finalScore, finalPlays, finalStreak, -1);
                saveMgr.saveToFile();

                if (!trick->isSaveRequested()) {
                    std::remove("status.dat");
                }

                setState(UIState::MENU);
                buildMenuButtons();
            }
            else {
                // back button
                setState(UIState::MENU);
                buildMenuButtons();
            }
            break;
        }
    }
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
        if (msg.message == WM_LBUTTONDOWN) playButtonSound();
        switch (currentState) {
        case UIState::MENU:               handleMenuMouse(msg); break;
        case UIState::SELECT_TRICK:       handleTrickSelectMouse(msg); break;
        case UIState::LEADERBOARD:        handleLeaderboardMouse(msg); break;
        case UIState::LEADERBOARD_TRICK:  handleLeaderboardTrickMouse(msg); break;
        case UIState::PLAYING:            handleGameMouse(msg); break;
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
    case UIState::PLAYING:            drawGameScreen(); break;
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