#include "GameState.h"
#include <iostream>

GameState::GameState()
    : nCards(0), currentRound(0), score(0), playCount(0),
    shuffleCount(0), deckState(0), hiddenSuit(-1), hiddenRank(-1),
    chosenSuit(-1), chosenRank(-1), elapsedSoFar(-1) {
}

// ---- 二进制存档格式（版本5） ----
// [4字节 文件标识] [4字节 版本号]
// [4字节 名称长度] [玩家名UTF-8] [4字节 魔术类型长度] [魔术类型UTF-8]
// [4字节 卡牌总数] [4字节 当前轮次] [4字节 得分] [4字节 游玩次数]
// [4字节 洗牌次数] [4字节 牌堆状态]
// [4字节 隐藏花色] [4字节 隐藏点数]        (版本3及以上新增)
// [4字节 选定花色] [4字节 选定点数]        (版本4及以上新增)
// [4字节 已游玩用时]                       (版本5及以上新增)
// [4字节 卡牌数量]  {[4字节 花色][4字节 点数]}×N组卡牌数据
// [4字节 初始卡牌数量]  {[4字节 花色][4字节 点数]}×N组卡牌数据  (版本4及以上新增)
bool GameState::save(const std::string& filepath) const {
    std::ofstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "[存档错误] 无法打开文件 " << filepath << std::endl;
        return false;
    }

    int magic = MAGIC;
    int ver = VERSION;
    file.write(reinterpret_cast<const char*>(&magic), sizeof(magic));
    file.write(reinterpret_cast<const char*>(&ver), sizeof(ver));

    auto writeStr = [&](const std::string& s) {
        int len = (int)s.size();
        file.write(reinterpret_cast<const char*>(&len), sizeof(len));
        file.write(s.c_str(), len);//返回字符串底层 char 数组首地址，纯字符数据
        };
    writeStr(playerName);
    writeStr(trickType);

    file.write(reinterpret_cast<const char*>(&nCards), sizeof(nCards));
    file.write(reinterpret_cast<const char*>(&currentRound), sizeof(currentRound));
    file.write(reinterpret_cast<const char*>(&score), sizeof(score));
    file.write(reinterpret_cast<const char*>(&playCount), sizeof(playCount));
    file.write(reinterpret_cast<const char*>(&shuffleCount), sizeof(shuffleCount));
    file.write(reinterpret_cast<const char*>(&deckState), sizeof(deckState));
    file.write(reinterpret_cast<const char*>(&hiddenSuit), sizeof(hiddenSuit));
    file.write(reinterpret_cast<const char*>(&hiddenRank), sizeof(hiddenRank));
    file.write(reinterpret_cast<const char*>(&chosenSuit), sizeof(chosenSuit));
    file.write(reinterpret_cast<const char*>(&chosenRank), sizeof(chosenRank));
    file.write(reinterpret_cast<const char*>(&elapsedSoFar), sizeof(elapsedSoFar));

    auto writeCards = [&](const std::vector<CardData>& cards) {
        int dsz = (int)cards.size();
        file.write(reinterpret_cast<const char*>(&dsz), sizeof(dsz));
        for (auto& cd : cards) {
            file.write(reinterpret_cast<const char*>(&cd.suit), sizeof(cd.suit));
            file.write(reinterpret_cast<const char*>(&cd.rank), sizeof(cd.rank));
        }
        };
    writeCards(deckCards);
    writeCards(initialDeckCards);

    file.close();
    return true;
}

bool GameState::load(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) return false;

    int magic, ver;
    file.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    file.read(reinterpret_cast<char*>(&ver), sizeof(ver));
    if (magic != MAGIC) { file.close(); return false; }

    auto readStr = [&]() -> std::string {
        int len; char buf[512];
        file.read(reinterpret_cast<char*>(&len), sizeof(len));
        if (len < 0 || len > 256) return "";
        file.read(buf, len); buf[len] = '\0';
        return std::string(buf);
        };
    playerName = readStr();
    trickType = readStr();
    if (playerName.empty() && trickType.empty()) { file.close(); return false; }

    file.read(reinterpret_cast<char*>(&nCards), sizeof(nCards));
    file.read(reinterpret_cast<char*>(&currentRound), sizeof(currentRound));
    file.read(reinterpret_cast<char*>(&score), sizeof(score));
    file.read(reinterpret_cast<char*>(&playCount), sizeof(playCount));

    if (ver >= 2) {
        file.read(reinterpret_cast<char*>(&shuffleCount), sizeof(shuffleCount));
        file.read(reinterpret_cast<char*>(&deckState), sizeof(deckState));
    }
    else { shuffleCount = 0; deckState = 0; }

    if (ver >= 3)
        file.read(reinterpret_cast<char*>(&hiddenSuit), sizeof(hiddenSuit));
    else hiddenSuit = -1;
    if (ver >= 3)
        file.read(reinterpret_cast<char*>(&hiddenRank), sizeof(hiddenRank));
    else hiddenRank = -1;

    if (ver >= 4) {
        file.read(reinterpret_cast<char*>(&chosenSuit), sizeof(chosenSuit));
        file.read(reinterpret_cast<char*>(&chosenRank), sizeof(chosenRank));
    }
    else { chosenSuit = -1; chosenRank = -1; }

    if (ver >= 5)
        file.read(reinterpret_cast<char*>(&elapsedSoFar), sizeof(elapsedSoFar));
    else elapsedSoFar = -1;

    auto readCards = [&]() -> std::vector<CardData> {
        int dsz; file.read(reinterpret_cast<char*>(&dsz), sizeof(dsz));
        if (dsz < 0 || dsz > 60) return {};
        std::vector<CardData> cards(dsz);
        for (int i = 0; i < dsz; ++i) {
            file.read(reinterpret_cast<char*>(&cards[i].suit), sizeof(cards[i].suit));
            file.read(reinterpret_cast<char*>(&cards[i].rank), sizeof(cards[i].rank));
        }
        return cards;
        };
    deckCards = readCards();
    if (ver >= 4) initialDeckCards = readCards();

    file.close();
    return true;
}

bool GameState::saveStatus() const { return save(STATUS_FILE); }
bool GameState::loadStatus() { return load(STATUS_FILE); }