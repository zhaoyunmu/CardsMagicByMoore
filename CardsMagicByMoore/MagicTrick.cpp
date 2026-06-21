#include "MagicTrick.h"

// 默认run函数 — 供没有重写该方法的子类使用。
// 按轮次依次调用performRound，全部结束后执行卡牌揭晓。
void MagicTrick::run() {
    std::cout << "\n========== " << deckSize << "张牌魔术 ==========" << std::endl;
    std::cout << "玩家：" << playerName << std::endl;
    std::cout << "从牌堆中任选一张卡牌并牢记于心。" << std::endl;

    for (int r = 1; r <= rounds; ++r) {
        std::cout << "\n--- 第 " << r << " / " << rounds << " 轮 ---" << std::endl;
        performRound();
    }

    std::cout << "\n========== 揭晓卡牌 ==========" << std::endl;
    revealCard();
}

// 基类存档函数：复制所有通用基础字段。
// 子类重写此函数以补充魔术专属数据（牌组、隐藏卡牌等）
bool MagicTrick::saveGame(GameState& state) const {
    state.playerName = playerName;
    state.trickType = getTrickType();
    state.nCards = deckSize;
    state.score = score;
    state.playCount = playCount;
    state.shuffleCount = shuffleCount;
    return true;
}

bool MagicTrick::loadGame(const GameState& state) {
    playerName = state.playerName;
    deckSize = state.nCards;
    score = state.score;
    playCount = state.playCount;
    shuffleCount = state.shuffleCount;
    return true;
}

// 全局共用暂停菜单 — 所有魔术类型逻辑完全一致。
// 调用saveGameToFile进行存档（多态机制会执行对应子类的完整存档逻辑）
PauseAction MagicTrick::handlePause() {
    std::cout << "\n===== 游戏已暂停 =====\n";
    std::cout << "输入 r 继续游戏\n"
        << "  1. 保存存档并继续游玩\n"
        << "  2. 保存存档并返回菜单\n"
        << "  3. 不保存直接退出\n"
        << "  4. 重新开始当前魔术\n"
        << "请选择：";
    std::string in; std::cin >> in;
    if (in == "r" || in == "R") return PAUSE_RESUME;
    int o = 0;
    try { size_t p; o = std::stoi(in, &p); if (p != in.length()) o = 0; }
    catch (...) { o = 0; }
    switch (o) {
    case 1: if (saveGameToFile()) std::cout << "存档保存成功。\n"; return PAUSE_SAVE_CONT;
    case 2: saveGameToFile(); return PAUSE_SAVE_EXIT;
    case 3: return PAUSE_EXIT_NOSAVE;
    case 4: return PAUSE_RESTART;
    default: return PAUSE_RESUME;
    }
}

// 快捷接口：序列化当前游戏状态并写入status.dat存档文件
bool MagicTrick::saveGameToFile() {
    GameState state;
    if (!saveGame(state)) return false;
    return state.saveStatus();
}