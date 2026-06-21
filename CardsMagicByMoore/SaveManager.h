#pragma once
#include <string>
#include <vector>
#include <fstream>

// 单条记录：魔术类型名称、游玩次数、总得分、连续猜对次数、最佳用时
struct MagicRecord {
    std::string typeName;
    int playCount;
    int totalScore;
    int streak;       // 连续猜对次数
    int bestTime;     // 最快猜对用时（单位秒，-1代表无记录）
};

// 存档管理器：二进制读写 MagicTrickLog.dat 文件
class SaveManager {
private:
    std::vector<MagicRecord> records;
    std::string filename;

    static const int MAGIC_NUM = 0x47414D45;   // "GAME" 标识（版本1，无连续答对字段）
    static const int MAGIC_NUM_V2 = 0x53415645; // "SAVE" 标识（版本2，新增连续答对字段）
    static const int MAGIC_NUM_V3 = 0x5452494D; // "TRIM" 标识（版本3，新增连续答对+最佳用时字段）

public:
    SaveManager(const std::string& fname);

    // 从文件加载记录，加载成功返回true
    bool loadFromFile();

    // 将记录写入文件
    void saveToFile();

    // 通过完整键名（玩家名_魔术类型）查找记录
    MagicRecord* find(const std::string& typeName);
    const MagicRecord* find(const std::string& typeName) const;

    // 新增或更新一条记录
    void addOrUpdate(const std::string& typeName, int score, int plays, int strk = 0, int bTime = -1);

    // 根据魔术类型后缀筛选全部记录（用于排行榜展示）
    std::vector<MagicRecord> getRecordsByTrickType(const std::string& suffix) const;

    // 删除所有名称以指定前缀开头的记录
    void removeByPrefix(const std::string& prefix);

    // 清空全部记录
    void clear() { records.clear(); }

    // 获取记录总条数
    int count() const { return (int)records.size(); }
};