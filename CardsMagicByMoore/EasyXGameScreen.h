#pragma once
#include <graphics.h>
#include <vector>
#include "Card.h"
#include "Deck.h"

// ==================== 游戏界面布局系统 ====================
// 全屏可视化布局，分为三个区域：
//   顶部状态栏 (48px)  — 暂停按钮、玩家名、分数、连胜
//   中间卡牌区 (flex)  — 展示卡牌，支持单行/三叠/网格布局
//   底部面板   (130px) — 消息文字、操作按钮
//
// 所有交互方法均为阻塞式（内建鼠标事件循环），返回用户点击结果。

struct GameRegion {
    int x, y, w, h;
};

class EasyXGameScreen {
public:
    // ==================== 区域常量 ====================
    static constexpr int STATUS_H = 48;
    static constexpr int PANEL_H = 130;
    static constexpr int CARD_W = 78;
    static constexpr int CARD_H = 110;

    // ==================== 布局区域 ====================
    static GameRegion getStatusBar();
    static GameRegion getCardArea();
    static GameRegion getPanelArea();

    // ==================== 背景绘制 ====================
    static void drawTableBackground();

    // ==================== 状态栏 ====================
    static void drawStatusBar(const wchar_t* player, int score, int streak, int elapsedSec = -1);
    // status bar click: returns 0=nothing, 1=pause, 2=hideCards toggle
    static int handleStatusBarClick(const ExMessage& msg);
    // status bar hover: returns 0=none, 1=pause, 2=hideCards
    static int getStatusBarHover(const ExMessage& msg);

    // ==================== 隐藏牌面 ====================
    static bool isHideCards();
    static void toggleHideCards();
    static void setHideCards(bool hide);

    // ==================== 卡牌绘制 ====================
    static void cardToDisplay(const Card<Suit, Rank>& card,
                              wchar_t* outSuit, wchar_t* outRank, bool& outIsRed);
    static void drawCardAt(int x, int y, const Card<Suit, Rank>& card, bool faceUp = true);

    // ==================== 布局方式 ====================
    static void drawCardRow(const std::vector<Card<Suit, Rank>>& cards, int startY);
    static void drawThreePiles(const std::vector<Card<Suit, Rank>>& p1,
                               const std::vector<Card<Suit, Rank>>& p2,
                               const std::vector<Card<Suit, Rank>>& p3, int startY,
                               bool forceFaceUp = false);
    static void drawCardGrid(const std::vector<Card<Suit, Rank>>& cards,
                             int cols, int startY);

    // ==================== 消息面板 ====================
    static void drawPanel(const wchar_t* message);
    static void drawPanelWithButtons(const wchar_t* message,
                                     const wchar_t* buttons[], int btnCount,
                                     int hoveredBtn = -1);

    // ==================== 交互方法（阻塞，返回点击结果） ====================
    static int waitForPileChoice();
    static int waitForCardChoice(const std::vector<Card<Suit, Rank>>& cards);
    static int waitForButtonChoice(const wchar_t* message,
                                   const wchar_t* buttons[], int btnCount);
    static void waitForConfirm(const wchar_t* message);

    // ==================== 辅助 ====================
    static void drawPileLabel(int x, int y, int w, const wchar_t* label, bool highlight);
    static void drawCardNumber(int cx, int cy, int num);

private:
    static bool s_hideCards;
};
