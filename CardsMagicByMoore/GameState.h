#pragma once
#include <string>
#include <vector>
#include <fstream>

const std::string STATUS_FILE = "status.dat";

// 可序列化卡牌数据（花色、点数存储为整数），用于二进制存档与读档
struct CardData {
    int suit;
    int rank;
};

// GameState：完整游戏进度快照，读写文件status.dat。
// 二进制文件包含标识头与版本字段，实现向下兼容。
//
// V1：仅基础字段
// V2：新增洗牌计数、牌堆状态
// V3：新增隐藏花色、隐藏点数（幸运停留魔术专用）
// V4：新增选定花色、选定点数、初始牌组（我是魔术师魔术专用）
// V5：新增已用时（我是魔术师计时存档）
class GameState {
private:
    static const int MAGIC = 0x47414D45;   // "GAME"文件标识
    static const int VERSION = 5;

public:
    std::string playerName;
    std::string trickType;
    int nCards;                   // 当前魔术使用的牌堆总张数
    int currentRound;             // 存档进度节点（轮次/步骤）
    int score;
    int playCount;
    int shuffleCount;
    int deckState;                // 0 = 已合并收牌，1 = 已分开发牌
    int hiddenSuit;               // 幸运停留魔术：隐藏卡牌花色（-1代表无）
    int hiddenRank;               // 幸运停留魔术：隐藏卡牌点数（-1代表无）
    int chosenSuit;               // 我是魔术师魔术：观众选定卡牌花色（-1代表无）
    int chosenRank;               // 我是魔术师魔术：观众选定卡牌点数（-1代表无）
    int elapsedSoFar;             // 我是魔术师魔术：存档前游玩总秒数（-1代表未记录）
    std::vector<CardData> deckCards;
    std::vector<CardData> initialDeckCards;   // 我是魔术师魔术：初始21张牌快照

    GameState();

    bool save(const std::string& filepath) const;   // 将二进制数据写入指定路径文件
    bool load(const std::string& filepath);          // 从指定路径文件读取二进制存档

    bool saveStatus() const;   // 快捷接口：保存至status.dat
    bool loadStatus();          // 快捷接口：读取status.dat存档

    bool hasData() const { return !deckCards.empty(); }
};