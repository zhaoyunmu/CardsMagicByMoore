#include "IMMagician.h"
#include <random>
#include <algorithm>
#include <vector>
#include <thread>
#include <chrono>

// ==================== 初始化 ====================

void IMMagician::initDeck() {
    std::vector<Card<Suit, Rank>> fullDeck;
    Suit suits[] = { Suit::SPADE, Suit::HEART, Suit::DIAMOND, Suit::CLUB };
    for (Suit s : suits)
        for (int r = (int)Rank::ACE; r <= (int)Rank::KING; ++r)
            fullDeck.push_back(Card<Suit, Rank>(s, static_cast<Rank>(r)));

    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(fullDeck.begin(), fullDeck.end(), g);

    deck = Deck<Card<Suit, Rank>>(N);
    for (int i = 0; i < N; ++i) deck.addCard(fullDeck[i]);

    // 保存初始牌组快照，用于最后揭晓展示
    initialDeck = deck;

    // 随机选定一张作为观众心中记住的牌
    std::uniform_int_distribution<int> dist(0, N - 1);
    int idx = dist(g);
    chosenCard = deck.getCard(idx);
    shuffleCount++;
}

IMMagician::IMMagician() : MagicTrick(N, 3), currentStep(0), pauseElapsed(-1), elapsedSeconds(-1), guessedCorrectly(false) {
    startTime = std::time(nullptr);
}

// ==================== 牌叠合并计算逻辑 ====================

void IMMagician::mergePiles(Deck<Card<Suit, Rank>> piles[3], int audiencePile, int playerChoice) {
    // 转换为从0开始下标
    int i = audiencePile - 1;       // 观众目标牌叠
    int j = (i + 1) % 3;           // 下一组牌叠（循环取模）
    int k = (i + 2) % 3;           // 剩余牌叠（循环取模）

    switch (playerChoice) {
    case 1: // 放顶部    ->  i + j + k
        deck = piles[i] + piles[j] + piles[k];
        break;
    case 2: // 放中间 ->  j + i + k
        deck = piles[j] + piles[i] + piles[k];
        break;
    case 3: // 放底部 ->  j + k + i
        deck = piles[j] + piles[k] + piles[i];
        break;
    }
}

// ==================== 单轮流程处理 ====================

bool IMMagician::doRound(int roundNum, bool skipMerge) {
    std::cout << "\n--- 第 " << roundNum << "/3 轮 ---\n";

    // 1) 分发为三叠牌
    Deck<Card<Suit, Rank>> pile1(N / 3), pile2(N / 3), pile3(N / 3);
    deck.splitIntoThreePiles(pile1, pile2, pile3);
    Deck<Card<Suit, Rank>> piles[3] = { pile1, pile2, pile3 };

    std::cout << "第1叠：" << pile1 << "\n第2叠：" << pile2 << "\n第3叠：" << pile3 << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // 2) 判断目标卡牌在哪一叠
    int audiencePile = 0;
    for (int p = 0; p < 3; ++p) {
        for (int c = 0; c < piles[p].getSize(); ++c) {
            if (piles[p].getCard(c) == chosenCard) {
                audiencePile = p + 1;  // 转换为1开始下标
                break;
            }
        }
        if (audiencePile > 0) break;
    }

    std::cout << "(观众) 我记住的牌在第 " << audiencePile << " 叠！" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // 第三轮无需合并，直接进入揭晓环节
    if (skipMerge) {
        deckState = 0;
        return true;
    }

    // 3) 询问玩家（魔术师）打算将目标牌叠放置的位置
    int choice = 0;
    while (choice < 1 || choice > 3) {
        std::cout << "你作为魔术师，打算把观众的牌叠放在哪个位置？\n"
            << "  1. 顶部\n"
            << "  2. 中间\n"
            << "  3. 底部\n"
            << "请选择(1-3，输入p暂停)：";
        std::string in; std::cin >> in;

        if (in == "p" || in == "P") {
            // 进入暂停前记录已游玩时长，冻结计时器
            pauseElapsed = (int)(std::time(nullptr) - startTime);
            PauseAction a = handlePause();
            if (a == PAUSE_EXIT_NOSAVE || a == PAUSE_SAVE_EXIT) {
                exitRequested = true; saveRequested = (a == PAUSE_SAVE_EXIT); return false;
            }
            if (a == PAUSE_RESTART) { restartRequested = true; return false; }
            // 恢复游戏时修正计时起点，扣除暂停消耗的时间
            startTime = std::time(nullptr) - pauseElapsed;
            pauseElapsed = -1;
            continue;
        }

        try { size_t p; choice = std::stoi(in, &p); if (p != in.length()) choice = 0; }
        catch (...) { choice = 0; }

        if (choice < 1 || choice > 3) std::cout << "请输入数字1、2或3。\n";
    }

    // 4) 合并三叠卡牌
    mergePiles(piles, audiencePile, choice);
    deckState = 0;
    return true;
}

// ==================== 最终揭晓卡牌 ====================

void IMMagician::revealCard() {
    std::cout << "\n--- 最终揭晓 ---\n";
    std::cout << "\"好了，我已经知道你记住的牌了！\"\n";

    // 展示初始完整牌组与序号
    std::cout << "\n最开始的" << N << "张卡牌如下：\n";
    for (int i = 0; i < initialDeck.getSize(); ++i) {
        std::cout << "  " << (i + 1) << ". " << initialDeck.getCard(i) << std::endl;
    }

    // 玩家进行猜测
    int pick = 0;
    while (pick < 1 || pick > N) {
        std::cout << "观众记住的是第几张牌？(1-" << N << "，输入p暂停)：";
        std::string in; std::cin >> in;

        if (in == "p" || in == "P") {
            pauseElapsed = (int)(std::time(nullptr) - startTime);
            PauseAction a = handlePause();
            if (a == PAUSE_EXIT_NOSAVE || a == PAUSE_SAVE_EXIT) {
                exitRequested = true; saveRequested = (a == PAUSE_SAVE_EXIT); return;
            }
            if (a == PAUSE_RESTART) { restartRequested = true; return; }
            startTime = std::time(nullptr) - pauseElapsed;
            pauseElapsed = -1;
            continue;
        }

        try { size_t p; pick = std::stoi(in, &p); if (p != in.length()) pick = 0; }
        catch (...) { pick = 0; }

        if (pick < 1 || pick > N) std::cout << "请输入1至" << N << "之间的数字。\n";
    }

    // 比对猜测结果
    std::cout << "\n========================================\n";
    if (initialDeck.getCard(pick - 1) == chosenCard) {
        streak++;
        elapsedSeconds = (int)(std::time(nullptr) - startTime);
        guessedCorrectly = true;
        std::cout << "回答正确！观众记住的卡牌是：" << chosenCard << std::endl;
        std::cout << "魔术表演成功！+10分！（连续答对：" << streak << "）" << std::endl;
        std::cout << "本局用时：" << elapsedSeconds << "秒" << std::endl;
        score += 10;
    }
    else {
        streak = 0;
        guessedCorrectly = false;
        std::cout << "猜错了……观众记住的卡牌是：" << chosenCard << std::endl;
        std::cout << "你的猜测：" << initialDeck.getCard(pick - 1) << std::endl;
        std::cout << "-5分。（连续答对清零）" << std::endl;
        score -= 5;
    }
    std::cout << "当前总分：" << score << std::endl;
    std::cout << "========================================\n";
}

// ==================== 魔术主运行循环 ====================

void IMMagician::run() {
    bool playing = true;
    while (playing) {
        // 全新开局
        if (currentStep == 0) {
            playCount++;
            initDeck();
            std::cout << "\n===== 我是魔术师魔术 =====" << std::endl;
            std::cout << "这里一共有" << N << "张牌：\n" << deck << std::endl;
            std::cout << "(观众) 我已经在心里记住一张牌了！" << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
        else {
            std::cout << "\n[读取存档继续] 第 " << currentStep << "/3 轮\n";
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        // 全新对局重置计时起点
        if (currentStep == 0) {
            startTime = std::time(nullptr);
        }

        // 第一轮（存档节点）
        if (currentStep <= 1) {
            currentStep = 1;
            if (!doRound(1)) {
                if (exitRequested) { playing = false; break; }
                if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            }
            currentStep = 2;  // 推进至下一轮
        }

        // 第二轮（存档节点）
        if (currentStep <= 2) {
            currentStep = 2;
            if (!doRound(2)) {
                if (exitRequested) { playing = false; break; }
                if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            }
            currentStep = 3;  // 推进至下一轮
        }

        // 第三轮，无需合并牌叠，直接进入揭晓
        if (currentStep <= 3) {
            currentStep = 3;
            if (!doRound(3, true)) {  // skipMerge = true 跳过合并
                if (exitRequested) { playing = false; break; }
                if (restartRequested) { restartRequested = false; currentStep = 0; continue; }
            }
            // 揭晓答案
            revealCard();
            if (exitRequested) { playing = false; break; }
            if (restartRequested) { restartRequested = false; currentStep = 0; continue; }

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
            }
        }
    }
}

// ==================== 存档、读档实现 ====================

bool IMMagician::saveGame(GameState& state) const {
    MagicTrick::saveGame(state);
    state.currentRound = currentStep;
    state.nCards = deck.getSize();
    state.chosenSuit = (int)chosenCard.getSuit();
    state.chosenRank = (int)chosenCard.getRank();
    // 如果处于暂停状态则记录暂停时已用时，否则记录当前总用时
    if (pauseElapsed >= 0)
        state.elapsedSoFar = pauseElapsed;
    else
        state.elapsedSoFar = (int)(std::time(nullptr) - startTime);
    state.deckCards.clear();
    for (int i = 0; i < deck.getSize(); ++i) {
        Card<Suit, Rank> c = deck.getCard(i);
        state.deckCards.push_back({ (int)c.getSuit(), (int)c.getRank() });
    }
    state.initialDeckCards.clear();
    for (int i = 0; i < initialDeck.getSize(); ++i) {
        Card<Suit, Rank> c = initialDeck.getCard(i);
        state.initialDeckCards.push_back({ (int)c.getSuit(), (int)c.getRank() });
    }
    return true;
}

bool IMMagician::loadGame(const GameState& state) {
    MagicTrick::loadGame(state);
    currentStep = state.currentRound;

    if (state.chosenSuit >= 0 && state.chosenRank >= 0) {
        chosenCard = Card<Suit, Rank>((Suit)state.chosenSuit, (Rank)state.chosenRank);
    }

    // 恢复已游玩时长，计时器从存档节点继续计时
    if (state.elapsedSoFar >= 0) {
        startTime = std::time(nullptr) - state.elapsedSoFar;
    }

    Deck<Card<Suit, Rank>> nd(state.deckCards.size());
    for (auto& cd : state.deckCards) nd.addCard(Card<Suit, Rank>((Suit)cd.suit, (Rank)cd.rank));
    deck = nd;

    Deck<Card<Suit, Rank>> initNd(state.initialDeckCards.size());
    for (auto& cd : state.initialDeckCards) initNd.addCard(Card<Suit, Rank>((Suit)cd.suit, (Rank)cd.rank));
    initialDeck = initNd;

    return true;
}