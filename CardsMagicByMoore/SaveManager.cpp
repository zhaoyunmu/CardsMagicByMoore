#include "SaveManager.h"
#include <iostream>

SaveManager::SaveManager(const std::string& fname) : filename(fname) {}

// ---- 二进制存档格式（版本3） ----
// [4字节 文件标识] [4字节 记录总条数]
// 单条记录结构：[4字节 名称长度] [UTF-8名称] [4字节 游玩次数] [4字节 总得分] [4字节 连续答对] [4字节 最佳用时]
//
// V1版本(MAGIC_NUM)：无连续答对、无最佳用时字段
// V2版本(MAGIC_NUM_V2)：新增连续答对，无最佳用时字段
// V3版本(MAGIC_NUM_V3)：同时包含连续答对、最佳用时字段
bool SaveManager::loadFromFile() {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) return false;
    
    //识版本
    int magic;
    file.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    if (magic != MAGIC_NUM && magic != MAGIC_NUM_V2 && magic != MAGIC_NUM_V3)
    {
        file.close(); return false;
    }
    bool hasStreak = (magic == MAGIC_NUM_V2 || magic == MAGIC_NUM_V3);
    bool hasBestTime = (magic == MAGIC_NUM_V3);
    
    //获取存储的数据个数（人数）
    int count;
    file.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (count < 0 || count > 100) { file.close(); return false; }


    records.clear();
    for (int i = 0; i < count; ++i) {
        int nameLen;
        file.read(reinterpret_cast<char*>(&nameLen), sizeof(nameLen));
        if (nameLen < 0 || nameLen > 256) { file.close(); return false; }

        char* buf = new char[nameLen + 1];
        file.read(buf, nameLen); buf[nameLen] = '\0';

        int pCount, tScore, str = 0, bTime = -1;
        file.read(reinterpret_cast<char*>(&pCount), sizeof(pCount));//次数
        file.read(reinterpret_cast<char*>(&tScore), sizeof(tScore));//得分
        if (hasStreak) file.read(reinterpret_cast<char*>(&str), sizeof(str));//连对
        if (hasBestTime) file.read(reinterpret_cast<char*>(&bTime), sizeof(bTime));//时间

        records.push_back({ std::string(buf), pCount, tScore, str, bTime });
        delete[] buf;
    }

    file.close();
    return true;
}

void SaveManager::saveToFile() {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "[存档错误] 无法打开文件 " << filename << " 进行写入。\n";
        return;
    }

    int magic = MAGIC_NUM_V3;
    file.write(reinterpret_cast<const char*>(&magic), sizeof(magic));

    int count = (int)records.size();
    file.write(reinterpret_cast<const char*>(&count), sizeof(count));

    for (auto& rec : records) {
        int nameLen = (int)rec.typeName.size();
        file.write(reinterpret_cast<const char*>(&nameLen), sizeof(nameLen));
        file.write(rec.typeName.c_str(), nameLen);
        file.write(reinterpret_cast<const char*>(&rec.playCount), sizeof(rec.playCount));
        file.write(reinterpret_cast<const char*>(&rec.totalScore), sizeof(rec.totalScore));
        file.write(reinterpret_cast<const char*>(&rec.streak), sizeof(rec.streak));
        file.write(reinterpret_cast<const char*>(&rec.bestTime), sizeof(rec.bestTime));
    }
    file.close();
}

//在主菜单中新增/更新记录
MagicRecord* SaveManager::find(const std::string& typeName) {
    for (auto& rec : records)
        if (rec.typeName == typeName) return &rec;
    return nullptr;
}

//排行榜
const MagicRecord* SaveManager::find(const std::string& typeName) const {
    for (const auto& rec : records)
        if (rec.typeName == typeName) return &rec;
    return nullptr;
}

// 键名格式：玩家名_魔术类型，示例："Alice_15_Card_Trick"
// 通过后缀匹配筛选对应魔术的全部记录，用于排行榜展示
std::vector<MagicRecord> SaveManager::getRecordsByTrickType(const std::string& suffix) const {
    std::vector<MagicRecord> result;
    for (const auto& rec : records) {
        if (rec.typeName.size() > suffix.size() &&
            rec.typeName.substr(rec.typeName.size() - suffix.size()) == suffix)
            result.push_back(rec);
    }
    return result;
}

//有则更新，无则新增
void SaveManager::addOrUpdate(const std::string& typeName, int score, int plays, int strk, int bTime) {
    MagicRecord* rec = find(typeName);
    if (rec) {
        rec->totalScore = score;
        rec->playCount = plays;
        rec->streak = strk;
        if (bTime >= 0) rec->bestTime = bTime;
    }
    else {
        records.push_back({ typeName, plays, score, strk, bTime });
    }
}

// 删除所有键名以指定前缀开头的记录（清空玩家数据功能专用）
void SaveManager::removeByPrefix(const std::string& prefix) {
    auto it = records.begin();
    while (it != records.end()) {
        if (it->typeName.find(prefix) == 0) it = records.erase(it);
        else ++it;
    }
}