#include "ClassicCardTrick.h"
#include <random>
#include <ctime>
#include <algorithm>
#include <vector>
#include <thread>
#include <chrono>
using namespace std;
//初始化

// 从完整52张洗牌牌组中随机抽取N张卡牌
void ClassicCardTrick::initDeck() {
    std::vector<Card<Suit, Rank>> fullDeck;
    Suit suits[] = { Suit::SPADE, Suit::HEART, Suit::DIAMOND, Suit::CLUB };
    for (Suit s : suits)
        for (int r = (int)Rank::ACE; r <= (int)Rank::KING; ++r)
            fullDeck.push_back(Card<Suit, Rank>(s, static_cast<Rank>(r)));//生成总牌堆

    std::random_device rd; 
    std::mt19937 g(rd());
    std::shuffle(fullDeck.begin(), fullDeck.end(), g);
    deck = Deck<Card<Suit, Rank>>(N);
    for (int i = 0; i < N; ++i) deck.addCard(fullDeck[i]);
    shuffleCount++;
}

ClassicCardTrick::ClassicCardTrick(int n, int target, int pileSize, const std::string& type)
    : MagicTrick(n, 3), N(n), TARGET(target), PILE_SIZE(pileSize),
    trickType(type), currentRound(0) {
    initDeck();
}

//核心操作

// 将整副牌循环分发拆分为三叠
void ClassicCardTrick::dealCards() {
    pile1 = Deck<Card<Suit, Rank>>(PILE_SIZE);
    pile2 = Deck<Card<Suit, Rank>>(PILE_SIZE);
    pile3 = Deck<Card<Suit, Rank>>(PILE_SIZE);
    deck.splitIntoThreePiles(pile1, pile2, pile3);
}

// 根据观众选择的牌叠，按指定位置重新合并整副牌
void ClassicCardTrick::gatherPiles(int chosen) {
    switch (chosen) {
    case 1: deck = pile2 + pile1 + pile3; break;  // 选中的牌叠放顶部
    case 2: deck = pile1 + pile2 + pile3; break;  // 选中的牌叠放中间
    case 3: deck = pile1 + pile3 + pile2; break;  // 选中的牌叠放底部
    }
}

// ---- 单轮流程与揭晓卡牌 ----

void ClassicCardTrick::performRound() {
    deckState = 1;
    dealCards();
    std::cout << "第1叠：" << pile1 << "\n第2叠：" << pile2 << "\n第3叠：" << pile3 << std::endl;

    int choice = 0;
    while (choice < 1 || choice > 3) {
        std::cout << "你选的是哪一叠？(输入1/2/3，输入p暂停)：";
        std::string in; std::cin >> in;
        if (in == "p" || in == "P") {
            PauseAction a = handlePause();
            if (a == PAUSE_EXIT_NOSAVE || a == PAUSE_SAVE_EXIT)
            {
                exitRequested = true; saveRequested = (a == PAUSE_SAVE_EXIT); return;
            }
            if (a == PAUSE_RESTART) { restartRequested = true; return; }
            continue;
        }
        try { size_t p; choice = std::stoi(in, &p); if (p != in.length()) choice = 0; }
        catch (...) { choice = 0; }
        if (choice < 1 || choice > 3) std::cout << "请输入1、2或3\n";
    }
    gatherPiles(choice);
    deckState = 0;
}

// 魔术师进行猜测：数学计算得出目标下标对应的卡牌
void ClassicCardTrick::revealCard() {
    std::cout << "\n魔术师猜出你选的卡牌是：" << deck.getCard(TARGET) << "！" << std::endl;
}

// ---- 游戏主循环 ----
// 三轮流程：发牌 → 选择牌叠 → 合并，之后揭晓卡牌、结算分数、询问是否重玩
void ClassicCardTrick::run() {
    bool playing = true;
    while (playing) {
        if (currentRound > 0) {
            std::cout << "\n从第 " << currentRound << "/" << rounds << " 轮继续游戏...\n";
        }
        else {
            playCount++; deckState = 0;
            if (deck.getSize() != N) initDeck();
            std::cout << "\n===== " << N << "张牌魔术 =====\n"
                << "从下面" << N << "张牌里记住一张：\n" << deck << std::endl;
        }

        for (int r = (currentRound > 0) ? currentRound : 1; r <= rounds; ++r) {
            currentRound = r;
            std::cout << "\n--- 第 " << r << "/" << rounds << " 轮 ---\n";
            performRound();
            if (exitRequested) { playing = false; break; }
            if (restartRequested) { restartRequested = false; initDeck(); currentRound = 0; break; }
            currentRound = r;
        }
        if (!playing) break;
        if (currentRound == 0) continue;//again用

        revealCard();

        std::cout << "\n所有" << N << "张卡牌如下：\n";
        for (int i = 0; i < N; ++i)
            std::cout << "  " << (i + 1) << ". " << deck.getCard(i) << std::endl;//展牌

        int pick = 0;
        while (pick < 1 || pick > N) {
            std::cout << "你最初记住的是第几张牌？(1-" << N << ")：";
            std::cin >> pick;
            if (std::cin.fail()) { std::cin.clear(); std::cin.ignore(10000, '\n'); pick = 0; std::cout << "请输入1到" << N << "之间的数字\n"; }
            else if (pick < 1 || pick > N) std::cout << "请输入1到" << N << "之间的数字\n";
        }

        if (deck.getCard(pick - 1) == deck.getCard(TARGET)) {
            streak++; score += 10;
            std::cout << "回答正确！+10分 当前总分：" << score << "（连续答对：" << streak << "）" << std::endl;
        }
        else {
            streak = 0; score -= 5;
            std::cout << "猜错了！-5分 当前总分：" << score << "（连续答对清零）" << std::endl;
        }

        char rp = ' ';
        while (rp != 'a' && rp != 'e') {
            std::cout << "再来一局？(a=再来 / e=退出)："; std::cin >> rp;
            if (std::cin.fail()) { std::cin.clear(); std::cin.ignore(10000, '\n'); rp = ' '; std::cout << "请输入a或e\n"; }
            else if (rp != 'a' && rp != 'e') std::cout << "请输入a或e\n";
        }
        if (rp == 'e') { playing = false; std::cout << "\n本局最终得分：" << score << std::endl; }
        else { initDeck(); currentRound = 0; }//重来
    }
}

// ---- 存档、读档 ----

bool ClassicCardTrick::saveGame(GameState& state) const {
    MagicTrick::saveGame(state);
    state.currentRound = currentRound;
    state.deckState = deckState;
    state.deckCards.clear();
    for (int i = 0; i < deck.getSize(); ++i) {
        Card<Suit, Rank> c = deck.getCard(i);
        state.deckCards.push_back({ (int)c.getSuit(), (int)c.getRank() });
    }
    return true;
}

bool ClassicCardTrick::loadGame(const GameState& state) {
    MagicTrick::loadGame(state);
    currentRound = state.currentRound;
    Deck<Card<Suit, Rank>> nd(N);
    for (auto& cd : state.deckCards)
        nd.addCard(Card<Suit, Rank>((Suit)cd.suit, (Rank)cd.rank));
    deck = nd;
    return true;
}