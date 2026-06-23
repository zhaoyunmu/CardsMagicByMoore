#pragma once
// 防止头文件重复包含

// EasyX图形库、字符串、容器、函数绑定依赖
#include <windows.h>
#include <graphics.h>
#include <string>
#include <vector>
#include <functional>
#include <algorithm>
#include "SaveManager.h"
#include "GameState.h"
#include "EasyXGameScreen.h"
#include "EasyXIMMagician.h"
#include "EasyXLuckyStayTrick.h"

// ==================== 窗口尺寸常量 ====================
constexpr int WINDOW_WIDTH = 960;
constexpr int WINDOW_HEIGHT = 640;

// ==================== 全局配色定义 ====================
constexpr COLORREF COLOR_FELT_DARK = RGB(18, 100, 50);
constexpr COLORREF COLOR_FELT_LIGHT = RGB(28, 130, 70);
constexpr COLORREF COLOR_FELT_EDGE = RGB(10, 60, 30);

constexpr COLORREF BTN_NORMAL = RGB(50, 50, 50);
constexpr COLORREF BTN_HOVER = RGB(80, 80, 80);
constexpr COLORREF BTN_GOLD = RGB(200, 170, 50);

constexpr COLORREF TEXT_WHITE = RGB(240, 240, 240);
constexpr COLORREF TEXT_GOLD = RGB(220, 190, 60);
constexpr COLORREF TEXT_RED = RGB(220, 50, 50);

constexpr COLORREF CARD_BG = RGB(250, 250, 245);
constexpr COLORREF CARD_BORDER = RGB(180, 180, 175);
constexpr COLORREF CARD_RED = RGB(200, 30, 30);
constexpr COLORREF CARD_BLACK = RGB(20, 20, 180);

// ==================== 界面页面状态枚举 ====================
enum class UIState {
    MENU,
    SELECT_TRICK,
    PLAYING,
    LEADERBOARD,
    LEADERBOARD_TRICK,
    PLAYER_STATS,
    DELETE_CONFIRM,
    GAME_OVER,
    EXIT
};

// 前向声明
class EasyXUI;

// ==================== 模态对话框控件 ====================
class Dialog {
public:
    enum class Result { NONE, OK, YES, NO, CANCEL };

private:
    std::wstring m_title;
    std::wstring m_message;
    std::vector<std::wstring> m_buttons;
    int m_hoverBtn = -1;
    Result m_result = Result::NONE;

    static constexpr int W = 420;
    static constexpr int H = 200;
    int m_x, m_y;

public:
    Dialog(const std::wstring& title, const std::wstring& message,
           const std::vector<std::wstring>& buttons);
    Result show();
    void draw();
    void handleMouse(const ExMessage& msg);
};

// ==================== 模态输入框控件 ====================
class InputDialog {
private:
    std::wstring m_title;
    std::wstring m_prompt;
    std::wstring m_text;
    int m_cursorPos = 0;
    bool m_showCursor = true;
    bool m_confirmed = false;
    bool m_cancelled = false;

    static constexpr int W = 420;
    static constexpr int H = 220;
    int m_x, m_y;

    void updateCursorVisibility();

public:
    InputDialog(const std::wstring& title, const std::wstring& prompt);
    std::wstring show(const std::wstring& defaultText = L"");
    void draw();
    void handleMouse(const ExMessage& msg);
    void handleChar(wchar_t ch);
};

// ==================== 通用按钮控件结构体 ====================
struct Button {
    int x, y, w, h;
    std::wstring text;
    COLORREF bgColor = BTN_NORMAL;
    COLORREF hoverColor = BTN_HOVER;
    COLORREF textColor = TEXT_WHITE;
    bool visible = true;
    bool enabled = true;

    Button() = default;
    Button(int _x, int _y, int _w, int _h, const std::wstring& _text)
        : x(_x), y(_y), w(_w), h(_h), text(_text) {}

    bool contains(int mx, int my) const;
    void draw(bool hovered = false) const;
};

// ==================== 卡牌静态绘制工具类 ====================
class EasyXCardPainter {
public:
    static void drawCard(int x, int y, int w, int h,
        const std::wstring& suitStr, const std::wstring& rankStr, bool isRed);
    static void drawCardBack(int x, int y, int w, int h);
    static void drawEmptySlot(int x, int y, int w, int h);
    static void drawCardRow(const std::vector<std::pair<std::wstring, std::wstring>>& cards,
        const std::vector<bool>& isRed, int startX, int startY, int cardW, int cardH, int spacing);
};

// ==================== UI主界面核心管理类 ====================
class EasyXUI {
private:
    UIState currentState = UIState::MENU;
    std::vector<Button> buttons;
    bool running = true;
    bool loadSaveOnNextGame = false;
    int m_leaderboardTrick = -1; // which trick's leaderboard is showing
    std::wstring playerName = L"玩家";
    SaveManager saveMgr = SaveManager("MagicTrickLog.dat");

    static const wchar_t* TRICK_LABELS[5];
    static const char* TRICK_TYPES[5];
    static const wchar_t* TRICK_SUITS[5];
    static const wchar_t* TRICK_DESCS[5];
    static const int TRICK_CARD_COUNTS[5];

    void buildMenuButtons();
    void buildTrickSelectButtons();
    void buildLeaderboardButtons();
    void buildLeaderboardTrickButtons();
    void buildPlayerStatsButtons();

    void drawMenu();
    void drawTrickSelect();
    void drawLeaderboard();
    void drawLeaderboardTrick();
    void drawPlayerStats();
    void drawDeleteConfirm();
    void drawGameOver();
    void drawGameScreen();

    void handleMenuMouse(const ExMessage& msg);
    void handleTrickSelectMouse(const ExMessage& msg);
    void handleLeaderboardMouse(const ExMessage& msg);
    void handleLeaderboardTrickMouse(const ExMessage& msg);
    void handlePlayerStatsMouse(const ExMessage& msg);
    void handleDeleteConfirmMouse(const ExMessage& msg);
    void handleGameOverMouse(const ExMessage& msg);
    void handleGameMouse(const ExMessage& msg);

public:
    EasyXUI();
    ~EasyXUI();

    void init();
    void handleEvents();
    void draw();
    void runMainLoop();

    bool isRunning() const;
    UIState getState() const;
    void setState(UIState s);
    void setPlayerName(const std::wstring& name);
    void refreshSaveData();

    static void drawBackground();
    static void drawTitle(const std::wstring& title, int y);
    static void drawStatusBar(const std::wstring& text);
};
