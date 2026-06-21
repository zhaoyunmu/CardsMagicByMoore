#pragma once
// 防止头文件重复包含

// EasyX图形库、字符串、容器、函数绑定依赖
#include <graphics.h>
#include <string>
#include <vector>
#include <functional>

// ==================== 窗口尺寸常量 ====================
// 图形窗口固定宽高
constexpr int WINDOW_WIDTH = 960;
constexpr int WINDOW_HEIGHT = 640;

// ==================== 全局配色定义 ====================
// 赌桌绿色背景系列
constexpr COLORREF COLOR_FELT_DARK = RGB(18, 100, 50);
constexpr COLORREF COLOR_FELT_LIGHT = RGB(28, 130, 70);
constexpr COLORREF COLOR_FELT_EDGE = RGB(10, 60, 30);

// 按钮常态/悬浮/金色特殊按钮色
constexpr COLORREF BTN_NORMAL = RGB(50, 50, 50);
constexpr COLORREF BTN_HOVER = RGB(80, 80, 80);
constexpr COLORREF BTN_GOLD = RGB(200, 170, 50);

// 文字白/金/红三种主题色
constexpr COLORREF TEXT_WHITE = RGB(240, 240, 240);
constexpr COLORREF TEXT_GOLD = RGB(220, 190, 60);
constexpr COLORREF TEXT_RED = RGB(220, 50, 50);

// 卡牌底色、边框、红黑花色文字色
constexpr COLORREF CARD_BG = RGB(250, 250, 245);
constexpr COLORREF CARD_BORDER = RGB(180, 180, 175);
constexpr COLORREF CARD_RED = RGB(200, 30, 30);
constexpr COLORREF CARD_BLACK = RGB(20, 20, 180);

// ==================== 界面页面状态枚举 ====================
// 标记当前打开哪个界面，用于切换渲染和鼠标逻辑
enum class UIState {
    MENU,               // 主菜单
    SELECT_TRICK,       // 选择魔术玩法
    PLAYING,            // 对局游戏界面
    LEADERBOARD,        // 总排行榜入口
    LEADERBOARD_TRICK,  // 单玩法排行榜详情
    PLAYER_STATS,       // 玩家个人数据页
    DELETE_CONFIRM,     // 删除数据确认弹窗
    GAME_OVER,          // 一局结束结算页
    EXIT                // 退出程序标记
};

// ==================== 通用按钮控件结构体 ====================
// 封装按钮所有属性与基础方法，统一绘制、点击判断
struct Button {
    int x, y, w, h;                // 坐标宽高
    std::wstring text;             // 按钮文字
    COLORREF bgColor = BTN_NORMAL; // 普通背景色
    COLORREF hoverColor = BTN_HOVER;// 鼠标悬浮背景色
    COLORREF textColor = TEXT_WHITE;// 文字颜色
    bool visible = true;           // 是否显示
    bool enabled = true;           // 是否可点击

    Button() = default;
    // 带参构造快速创建按钮
    Button(int _x, int _y, int _w, int _h, const std::wstring& _text)
        : x(_x), y(_y), w(_w), h(_h), text(_text) {
    }

    // 判断鼠标坐标是否落在按钮范围内
    bool contains(int mx, int my) const;
    // 绘制按钮，hovered标记是否鼠标悬浮
    void draw(bool hovered = false) const;
};

// ==================== 卡牌静态绘制工具类 ====================
// 全部静态方法，统一封装卡牌绘制逻辑，各处界面直接调用
class EasyXCardPainter {
public:
    // 绘制正面卡牌：花色、点数、是否红色花色
    static void drawCard(int x, int y, int w, int h,
        const std::wstring& suitStr, const std::wstring& rankStr, bool isRed);

    static void drawCardBack(int x, int y, int w, int h); // 卡牌背面
    static void drawEmptySlot(int x, int y, int w, int h);// 空白卡槽占位

    // 批量横向绘制一排卡牌
    static void drawCardRow(const std::vector<std::pair<std::wstring, std::wstring>>& cards,
        const std::vector<bool>& isRed, int startX, int startY, int cardW, int cardH, int spacing);
};

// ==================== UI主界面核心管理类 ====================
// 管控全局界面状态、按钮、渲染、鼠标事件、页面切换
class EasyXUI {
private:
    UIState currentState = UIState::MENU; // 当前页面状态
    std::vector<Button> buttons;          // 当前页面所有按钮集合
    bool running = true;                  // 主循环运行标记
    std::wstring playerName = L"玩家";    // 当前玩家名称

    // 根据页面，生成对应界面的按钮
    void buildMenuButtons();
    void buildTrickSelectButtons();
    void buildLeaderboardButtons();

    // 各页面专属绘制函数
    void drawMenu();
    void drawTrickSelect();
    void drawLeaderboard();
    void drawLeaderboardTrick();
    void drawPlayerStats();
    void drawDeleteConfirm();
    void drawGameOver();

    // 各页面鼠标消息处理逻辑
    void handleMenuMouse(const ExMessage& msg);
    void handleTrickSelectMouse(const ExMessage& msg);
    void handleLeaderboardMouse(const ExMessage& msg);
    void handleLeaderboardTrickMouse(const ExMessage& msg);
    void handlePlayerStatsMouse(const ExMessage& msg);
    void handleDeleteConfirmMouse(const ExMessage& msg);
    void handleGameOverMouse(const ExMessage& msg);

public:
    EasyXUI();
    ~EasyXUI();

    // 初始化窗口、资源
    void init();
    // 统一处理鼠标、窗口消息
    void handleEvents();
    // 整体渲染画面
    void draw();
    // 启动图形主循环（持续刷新+事件监听）
    void runMainLoop();

    // 只读获取运行状态、当前页面
    bool isRunning() const;
    UIState getState() const;
    // 修改页面、玩家名
    void setState(UIState s);
    void setPlayerName(const std::wstring& name);

    // 全局公用静态绘制工具：背景、标题、底部状态栏
    static void drawBackground();
    static void drawTitle(const std::wstring& title, int y);
    static void drawStatusBar(const std::wstring& text);
};