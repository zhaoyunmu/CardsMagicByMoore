#include "LuckyStayTrick.h"
#include <random>
#include <algorithm>
#include <vector>
#include <thread>
#include <chrono>
#include <windows.h>
using namespace std;

//初始化魔术

void LuckyStayTrick::initTrick() {
    //创造总牌堆
    std::vector<Card<Suit, Rank>> fullDeck;
    Suit suits[] = { Suit::SPADE, Suit::HEART, Suit::DIAMOND, Suit::CLUB };
    for (Suit s : suits)
        for (int r = (int)Rank::ACE; r <= (int)Rank::KING; ++r)
            fullDeck.push_back(Card<Suit, Rank>(s, static_cast<Rank>(r)));

    std::random_device rd;// 向操作系统请求真随机数
    std::mt19937 g(rd()); // 用真随机数初始化梅森旋转算法
    std::shuffle(fullDeck.begin(), fullDeck.end(), g);

    // 取出前4张卡牌
    half = Deck<Card<Suit, Rank>>(N / 2);
    for (int i = 0; i < N / 2; ++i) half.addCard(fullDeck[i]);

    // 自身拼接复制，凑齐8张（模拟将一副牌对半撕开）
    deck = half *2;
    shuffleCount++;
}

LuckyStayTrick::LuckyStayTrick()
    : MagicTrick(N, 1), currentStep(0), hasHiddenCard(false) {
    initTrick();
}

// 工具函数：将第一张卡牌移至牌堆末尾
static void rotateLeft(Deck<Card<Suit, Rank>>& d) {
    if (d.getSize() <= 1) return;
    Card<Suit, Rank> first = d.getCard(0);
    d.removeFirstCard();
    d.addCard(first);
}

// 第2步：输入姓名长度

void LuckyStayTrick::step2_nameLength() {
    std::cout << "\n--- 第2步：输入你的姓名 ---\n";
    Sleep(1000);
    int n = 0;
    bool ok = false;
    while (!ok) {
        std::cout << "你的姓名一共有几个字母？(1-10，输入p暂停)：";
        std::string in; std::cin >> in;

        if (in == "p" || in == "P") {
            // 调用该函数前已将currentStep赋值为2
            PauseAction a = handlePause();
            if (a == PAUSE_EXIT_NOSAVE || a == PAUSE_SAVE_EXIT) {
                exitRequested = true; saveRequested = (a == PAUSE_SAVE_EXIT); return;
            }
            if (a == PAUSE_RESTART) { restartRequested = true; return; }
            continue;
        }

        try { size_t p; n = std::stoi(in, &p); if (p != in.length()) throw std::exception(); }
        catch (...) { std::cout << "请输入合法数字！" << std::endl; continue; }

        if (n < 1) std::cout << "别开玩笑啦！" << std::endl;
        else if (n > 10) std::cout << "名字这么长？难道你是外国人吗？" << std::endl;
        else ok = true;
    }
    if (exitRequested || restartRequested) return;

    std::cout << "\n好！"<<n<<"个字！那我们将第一张牌移到末尾，重复" << n << "次：\n";
    const char* counts[10] = {
        "一", "二", "三", "四", "五",
        "六", "七", "八", "九", "十"
    };
    for (int i = 0; i < n; ++i) {
        rotateLeft(deck);
        std::cout << "  第" << counts[i] << "次：" << deck << std::endl;
        Sleep(400);
    }
}

//第3步：将顶部三张牌插入牌堆中间

void LuckyStayTrick::step3_insertThree() {
    std::cout << "\n--- 第3步：将三张卡牌插入牌堆中部 ---\n";
    Sleep(1000);
    std::cout << "取出顶部三张牌，插入牌堆中间...\n";
    deck.insertFirstNAfterM(3, 3);
    Sleep(1000);
    std::cout << "当前牌堆：" << deck << std::endl;
}

// 第4步：记住并隐藏一张卡牌

void LuckyStayTrick::step4_hideCard() {
    std::cout << "\n--- 第4步：记住你的专属卡牌 ---\n";
    if (deck.getSize() < 1) return;
    Sleep(1000);
    Card<Suit, Rank> first = deck.getCard(0);
    hiddenCard = first;
    hasHiddenCard = true;

    std::cout << "第一张卡牌是：" << hiddenCard << std::endl;
    Sleep(2000);
    std::cout << "请记住这张牌，然后把它藏好！" << std::endl;
    Sleep(1000);
    deck.removeFirstCard();
    std::cout << "移除该卡牌后剩余牌堆：" << deck << std::endl;
    Sleep(1000);
}

// 第5步：选择性别

void LuckyStayTrick::step5_gender() {
    std::cout << "\n--- 第5步：选择性别 ---\n";
    Sleep(1000);
    int gender = 0;
    bool ok = false;
    while (!ok) {
        std::cout << "如果你是男生，移除1张牌。\n";
        Sleep(1500);
        cout<< "如果你是女生，移除2张牌。\n";
        Sleep(1500);
        cout<< "请选择(1.男生 / 2.女生，输入p暂停)：";
        std::string in; std::cin >> in;

        if (in == "p" || in == "P") {
            // 调用该函数前已将currentStep赋值为5
            PauseAction a = handlePause();
            if (a == PAUSE_EXIT_NOSAVE || a == PAUSE_SAVE_EXIT) {
                exitRequested = true; saveRequested = (a == PAUSE_SAVE_EXIT); return;
            }
            if (a == PAUSE_RESTART) { restartRequested = true; return; }
            continue;
        }

        try { size_t p; gender = std::stoi(in, &p); if (p != in.length()) throw std::exception(); }
        catch (...) { std::cout << "请输入选项内的数字！" << std::endl; continue; }

        if (gender != 1 && gender != 2) {
            std::cout << "请输入选项内的数字！" << std::endl;
        }
        else {
            ok = true;
        }
    }
    if (exitRequested || restartRequested) return;

    int discard = (gender == 1) ? 1 : 2;
    std::cout << (gender == 1 ? "男生" : "女生") << "！移除" << discard << "张卡牌...\n";
    Sleep(2000);
    for (int i = 0; i < discard; ++i) {
        if (deck.getSize() > 0) deck.removeFirstCard();
    }
    std::cout << "当前剩余牌堆：" << deck << std::endl;
    Sleep(1500);
}

//第6步：幸运咒语 BELUCKY

void LuckyStayTrick::step6_belucky() {
    std::cout << "\n--- 第6步：念出幸运咒语 BELUCKY ---\n";
    cout << "接下来，我们一起喊出能让幸运降临的咒语：BELUCKY\n";
    Sleep(1000);
    cout << "我们来大声拼写出来吧！！！\n";
    Sleep(1000);
    cout << "每念一个字母，我们就把第一张牌放到牌堆底部吧！来：\n \n";
    const char* spell = "BELUCKY";
    for (int i = 0; i < 7; ++i) {
        rotateLeft(deck);
        std::cout << spell[i] << "：" << deck << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
    }
    Sleep(1000);
}

// 第7步：好运筛选流程

void LuckyStayTrick::step7_goodLuck() {
    std::cout << "\n--- 第7步：最后的好运筛选 ---\n";
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    cout << "好的！让我们来做最后的祈福吧！\n";

    Sleep(1000);
    cout << "念“好运留下来”时，把第一张牌放到牌堆底下\n";
    Sleep(1500);
    cout << "念“烦恼丢出去”时，把第一张牌丢掉！\n";
    Sleep(1500);
    cout << "来，跟我念：\n";
    Sleep(1000);
    while (deck.getSize() > 1) {
        // 留住好运：第一张移到末尾
        std::cout << "好运留下来！：";
        rotateLeft(deck);
        std::cout << deck << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(400));

        if (deck.getSize() <= 1) break;

        // 丢掉烦恼：移除第一张卡牌
        std::cout << "烦恼丢出去！：";
        deck.removeFirstCard();
        std::cout << deck << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
    }
    Sleep(2000);
    std::cout << "\n那么最后剩下的卡牌是：" << deck.getCard(0)<<" !" << std::endl;
}

//揭晓结果 

void LuckyStayTrick::revealCard() {
    if (deck.getSize() < 1) {
        std::cout << "牌堆中已经没有卡牌了！" << std::endl;
        return;
    }

    Card<Suit, Rank> lastCard = deck.getCard(0);

    std::cout << "\n========================================\n";
    if (hasHiddenCard && lastCard == hiddenCard) {
        streak++;
        std::cout << "最后剩下的卡牌和你隐藏的卡牌完全一致！" << std::endl;
        std::cout << "两张卡牌都是：" << lastCard << std::endl;
        std::cout << "太神奇了！+10分！（连续猜对：" << streak << "）" << std::endl;
        score += 10;
    }
    else {
        streak = 0;
        std::cout << "最后剩下的卡牌是：" << lastCard << std::endl;
        if (hasHiddenCard) {
            std::cout << "你之前隐藏的卡牌是：" << hiddenCard << std::endl;
        }
        std::cout << "这次没有匹配成功...-5分。（连续答对清零）" << std::endl;
        score -= 5;
    }
    std::cout << "当前总分：" << score << std::endl;
    std::cout << "========================================\n";
}

// 魔术主运行流程

void LuckyStayTrick::run() {
    bool playing = true;
    while (playing) {
        // 全新对局 / 读取存档继续
        if (currentStep == 0) {
            playCount++;
            initTrick();
            std::cout << "\n===== 好运留下魔术 =====\n";
            Sleep(2000);
            std::cout << "我们先随机抽取4张牌....\n"; Sleep(500);
            std::cout << "初始牌堆：" << half << std::endl; Sleep(2000);
            cout << "现在！我们把它们撕成两半并且合在一起：\n"; Sleep(500);
            std::cout << "撕成两半后牌堆：" << deck << std::endl; 
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
        else {
            std::cout << "\n[读取存档继续] 第 " << currentStep << "/7 步\n";
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        // ---- 第2步：输入姓名（交互节点，支持存档） ----
        if (currentStep <= 2) {
            currentStep = 2;
            step2_nameLength();
            if (exitRequested) { playing = false; break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            // 自动执行第3、4步
            step3_insertThree();
            std::this_thread::sleep_for(std::chrono::seconds(2));
            step4_hideCard();
            std::this_thread::sleep_for(std::chrono::seconds(2));
            currentStep = 5;
        }

        // ---- 第5步：选择性别（交互节点，支持存档） ----
        if (currentStep <= 5) {
            currentStep = 5;
            step5_gender();
            if (exitRequested) { playing = false; break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            // 自动执行第6、7步
            step6_belucky();
            std::this_thread::sleep_for(std::chrono::seconds(2));
            step7_goodLuck();
            std::this_thread::sleep_for(std::chrono::seconds(2));
            // 结算分数、揭晓结果
            revealCard();

            // 询问是否再来一局
            char rp = ' ';
            while (rp != 'a' && rp != 'e') {
                std::cout << "再来一局？(a=再来 / e=退出)："; std::cin >> rp;
                if (std::cin.fail()) { std::cin.clear(); std::cin.ignore(10000, '\n'); rp = ' '; std::cout << "请输入a或e\n"; }
                else if (rp != 'a' && rp != 'e') std::cout << "请输入a或e\n";
            }

            if (rp == 'e') {
                playing = false;
                std::cout << "\n本局最终得分：" << score << std::endl;
            }
            else {
                currentStep = 0;
                hasHiddenCard = false;
            }
        }
    }
}

// ==================== 存档、读档实现 ====================

bool LuckyStayTrick::saveGame(GameState& state) const {
    MagicTrick::saveGame(state);
    state.currentRound = currentStep;
    state.nCards = deck.getSize();
    state.hiddenSuit = hasHiddenCard ? (int)hiddenCard.getSuit() : -1;
    state.hiddenRank = hasHiddenCard ? (int)hiddenCard.getRank() : -1;
    state.deckCards.clear();
    for (int i = 0; i < deck.getSize(); ++i) {
        Card<Suit, Rank> c = deck.getCard(i);
        state.deckCards.push_back({ (int)c.getSuit(), (int)c.getRank() });
    }
    return true;
}

bool LuckyStayTrick::loadGame(const GameState& state) {
    MagicTrick::loadGame(state);
    currentStep = state.currentRound;

    if (state.hiddenSuit >= 0 && state.hiddenRank >= 0) {
        hiddenCard = Card<Suit, Rank>((Suit)state.hiddenSuit, (Rank)state.hiddenRank);
        hasHiddenCard = true;
    }
    else {
        hasHiddenCard = false;
    }

    Deck<Card<Suit, Rank>> nd(state.deckCards.size());
    for (auto& cd : state.deckCards) {
        nd.addCard(Card<Suit, Rank>((Suit)cd.suit, (Rank)cd.rank));
    }
    deck = nd;
    return true;
}