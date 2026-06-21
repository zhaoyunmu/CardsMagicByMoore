// ---- 程序主入口 ----
// 负责主菜单循环、玩家信息管理、排行榜展示，
// 以及所有魔术类型的存档、读档、数据统计生命周期管理。
// 通过工厂函数 createTrick() 创建各类魔术对象，
// 依托多态 MagicTrick 统一接口运行魔术流程。

#include <iostream>
#include <fstream>
#include <algorithm>
#include "FifteenCardTrick.h"
#include "TwentyOneCardTrick.h"
#include "TwentySevenCardTrick.h"
#include "LuckyStayTrick.h"
#include "IMMagician.h"
#include "SaveManager.h"
#include "GameState.h"

using namespace std;

const string DAT_FILENAME = "MagicTrickLog.dat";
const string TRICK_TYPES[5] = { "15_Card_Trick", "21_Card_Trick", "27_Card_Trick", "Lucky_Stay_Trick", "Magician_Trick" };
const string TRICK_LABELS[5] = { "15张牌魔术", "21张牌魔术", "27张牌魔术", "好运留下魔术", "我是魔术师魔术" };

// ==================== 工具函数 ====================

static int showMainMenu() {
    int c = 0;
    while (c < 1 || c > 6) {
        cout << "\n========== 主菜单 ==========" << endl;
        cout << "  1. 新游戏" << endl;
        cout << "  2. 读取存档" << endl;
        cout << "  3. 排行榜" << endl;
        cout << "  4. 切换玩家" << endl;
        cout << "  5. 清空玩家数据" << endl;
        cout << "  6. 退出程序" << endl;
        cout << "请选择(1-6)：";
        cin >> c;
        if (cin.fail()) { cin.clear(); cin.ignore(10000, '\n'); c = 0; }
        else if (c < 1 || c > 6) cout << "请输入1至6之间的数字" << endl;
    }
    return c;
}

// 选择魔术模式；返回0=返回主菜单，1-5对应各类魔术
static int chooseMode(bool showMenu = true) {
    if (showMenu) {
        cout << "\n选择魔术：" << endl;
        cout << "  1. 15张牌魔术" << endl;
        cout << "  2. 21张牌魔术" << endl;
        cout << "  3. 27张牌魔术" << endl;
        cout << "  4. 好运留下魔术" << endl;
        cout << "  5. 我是魔术师魔术" << endl;
    }
    cout << "输入1-5，输入e返回菜单：";
    string in; cin >> in;
    if (in == "e" || in == "E") return 0;
    int m = 0;
    try { size_t p; m = std::stoi(in, &p); if (p != in.length()) m = 0; }
    catch (...) { m = 0; }
    while (m < 1 || m > 5) {
        cout << "请输入1-5，或输入e返回菜单：";
        cin >> in;
        if (in == "e" || in == "E") return 0;
        try { size_t p; m = std::stoi(in, &p); if (p != in.length()) m = 0; }
        catch (...) { m = 0; }
    }
    return m;
}

//多态：根据mode参数创建对应的魔术对象
static MagicTrick* createTrick(int mode) {
    switch (mode) {
    case 1: return new FifteenCardTrick();
    case 2: return new TwentyOneCardTrick();
    case 3: return new TwentySevenCardTrick();
    case 4: return new LuckyStayTrick();
    case 5: return new IMMagician();
    default: return new TwentyOneCardTrick();
    }
}

// 检测status.dat是否存在匹配当前玩家+魔术类型的存档
static bool checkSavedGame(const string& player, const string& trickType, int& outRound, int& outElapsed) {
    GameState st;
    if (st.loadStatus() && st.playerName == player && st.trickType == trickType) {
        outRound = st.currentRound;
        outElapsed = st.elapsedSoFar;
        return true;
    }
    outElapsed = -1;
    return false;
}

// ==================== 玩家数据统计展示 ====================

static void showPlayerStats(const string& playerName, SaveManager& mgr) {
    cout << "\n=== 当前玩家：" << playerName << " ===" << endl;
    for (int i = 0; i < 5; ++i) {
        string key = playerName + "_" + TRICK_TYPES[i];
        const MagicRecord* rec = mgr.find(key);
        int plays = rec ? rec->playCount : 0;
        int score = rec ? rec->totalScore : 0;

        int round, elapsed;
        bool hasSave = checkSavedGame(playerName, TRICK_TYPES[i], round, elapsed);

        cout << "  " << (i + 1) << ". " << TRICK_LABELS[i];
        if (plays == 0 && score == 0 && !hasSave) {
            cout << "：游玩0次，总得分0" << endl;
        }
        else {
            cout << "：游玩" << plays << "次，总得分" << score;
            if (hasSave) {
                int total = (TRICK_TYPES[i] == "Lucky_Stay_Trick") ? 7 : 3;
                const char* label = (TRICK_TYPES[i] == "Lucky_Stay_Trick") ? "步骤" : "轮次";
                cout << "（存档进度：" << label << " " << round << "/" << total;
                if (TRICK_TYPES[i] == "Magician_Trick" && elapsed >= 0) {
                    cout << "，已用时：" << elapsed << "秒";
                }
                cout << "）";
            }
            cout << endl;
        }
    }
}

// ==================== 排行榜展示 ====================

static void showLeaderboardForTrick(SaveManager& mgr, int trickIndex) {
    cout << "\n============= " << TRICK_LABELS[trickIndex] << " 排行榜 =============" << endl;
    auto recs = mgr.getRecordsByTrickType(TRICK_TYPES[trickIndex]);

    bool isMagician = (TRICK_TYPES[trickIndex] == "Magician_Trick");

    if (isMagician) {
        // 排序规则：先按最佳用时升序，再按总分降序，最后按连续答对次数降序
        sort(recs.begin(), recs.end(), [](const MagicRecord& a, const MagicRecord& b) {
            bool aHas = (a.bestTime >= 0);
            bool bHas = (b.bestTime >= 0);
            if (aHas != bHas) return aHas > bHas;  // 有计时记录的排在前面
            if (aHas && bHas && a.bestTime != b.bestTime) return a.bestTime < b.bestTime;
            if (a.totalScore != b.totalScore) return a.totalScore > b.totalScore;
            return a.streak > b.streak;
            });
    }
    else {
        sort(recs.begin(), recs.end(), [](const MagicRecord& a, const MagicRecord& b) {
            if (a.totalScore != b.totalScore) return a.totalScore > b.totalScore;
            return a.streak > b.streak;
            });
    }

    for (int i = 0; i < 10; ++i) {
        cout << "  " << (i + 1) << ". ";
        if (i < (int)recs.size()) {
            string key = recs[i].typeName;
            string pName = key.substr(0, key.size() - TRICK_TYPES[trickIndex].size() - 1);
            cout << pName;
            if (isMagician && recs[i].bestTime >= 0) {
                cout << "  [" << recs[i].bestTime << "秒]";
            }
            cout << "  总分：" << recs[i].totalScore << "  游玩次数："
                << recs[i].playCount << "  最高连续答对：" << recs[i].streak;
        }
        else {
            cout << "(暂无数据)";
        }
        cout << endl;
    }
}

// ==================== 启动一局魔术流程 ====================
// tryLoad = true  -> 读取status.dat存档与本地统计记录
// tryLoad = false -> 全新开局（对应菜单“新游戏”）
// 重新游玩的逻辑写在魔术内部run函数中，本函数每选择一次魔术仅执行一次
static void runGame(const string& playerName, bool tryLoad, SaveManager& mgr, bool showMenu = true) {
    int mode = chooseMode(showMenu);
    if (mode == 0) return;  // 用户输入e，返回主菜单
    string trickType = TRICK_TYPES[mode - 1];
    string logKey = playerName + "_" + trickType;

    MagicTrick* trick = createTrick(mode);
    trick->setPlayerName(playerName);

    bool loaded = false;

    // 尝试读取本地进度存档 status.dat
    if (tryLoad) {
        GameState saved;
        if (saved.loadStatus() && saved.playerName == playerName &&
            saved.trickType == trickType) {
            trick->loadGame(saved);
            loaded = true;
            {
                int total = (trickType == "Lucky_Stay_Trick") ? 7 : 3;
                const char* label = (trickType == "Lucky_Stay_Trick") ? "步骤" : "轮次";
                cout << "存档读取成功，从" << label << " "
                    << saved.currentRound << "/" << total << "继续游戏。" << endl;
            }
        }
    }

    // 从统计文件读取历史得分、游玩次数、连续答对记录
    if (tryLoad) {
        mgr.loadFromFile();
        if (const MagicRecord* rec = mgr.find(logKey)) {
            trick->setScore(rec->totalScore);
            trick->setPlayCount(rec->playCount);
            trick->setStreak(rec->streak);
        }
    }

    // ---- 运行魔术 ----
    trick->run();

    int finalScore = trick->getScore();
    int finalPlays = trick->getPlayCount();
    int finalStreak = trick->getStreak();
    int finalBestTime = -1;  // 仅我是魔术师魔术记录用时

    // ---- 我是魔术师魔术 最佳用时逻辑 ----
    if (trickType == "Magician_Trick") {
        IMMagician* mag = dynamic_cast<IMMagician*>(trick);
        if (mag && mag->wasGuessCorrect()) {
            int newTime = mag->getElapsedSeconds();
            mgr.loadFromFile();
            const MagicRecord* oldRec = mgr.find(logKey);

            if (oldRec == nullptr || oldRec->bestTime < 0) {
                // 无历史记录，创建新纪录
                finalBestTime = newTime;
                cout << "\n恭喜创造新纪录！用时：" << newTime << "秒" << endl;
            }
            else if (newTime < oldRec->bestTime) {
                // 比历史记录更快，更新纪录
                finalBestTime = newTime;
                cout << "\n恭喜打破纪录！本次用时：" << newTime << "秒"
                    << "（原纪录：" << oldRec->bestTime << "秒）" << endl;
            }
            else {
                // 慢于历史最佳，不更新纪录
                cout << "\n本次用时：" << newTime << "秒（历史最佳：" << oldRec->bestTime << "秒）" << endl;
                cout << "未能刷新纪录。" << endl;
            }
        }
    }

    // 保存本局统计数据（仅魔术师魔术存入最佳用时）
    mgr.loadFromFile();
    mgr.addOrUpdate(logKey, finalScore, finalPlays, finalStreak, finalBestTime);

    bool wasSaveExit = trick->isSaveRequested();
    bool wasExitNoSave = trick->isExitRequested() && !trick->isSaveRequested();

    if (wasSaveExit) {
        mgr.saveToFile();
        cout << "本局数据已保存。" << endl;
    }
    else if (!wasExitNoSave) {
        // 正常中途退出，询问是否保存数据
        char c = ' ';
        while (c != 'y' && c != 'n') {
            cout << "是否保存本局数据？(y/n)：";
            cin >> c;
            if (cin.fail()) { cin.clear(); cin.ignore(10000, '\n'); c = ' '; }
            else if (c != 'y' && c != 'n') cout << "请输入y或n\n";
        }
        if (c == 'y') mgr.saveToFile();
        std::remove("status.dat");
    }

    delete trick;
}

// ==================== 程序入口主函数 ====================

int main() {
    cout << "======================================" << endl;
    cout << "        卡牌魔术模拟系统" << endl;
    cout << "======================================" << endl;

    string playerName;
    cout << "请输入你的玩家名称：";
    cin >> playerName;

    SaveManager mgr(DAT_FILENAME);
    mgr.loadFromFile(); // 读取本地历史统计记录

    bool programRunning = true;
    while (programRunning) {
        int choice = showMainMenu();

        switch (choice) {
        case 1: // 新游戏
            runGame(playerName, false, mgr);
            break;

        case 2: { // 读取存档
            showPlayerStats(playerName, mgr);
            cout << "\n读取存档：程序将恢复上次游玩进度。" << endl;
            runGame(playerName, true, mgr, false);
            break;
        }

        case 3: { // 排行榜
            mgr.loadFromFile();
            bool lbRunning = true;
            while (lbRunning) {
                cout << "\n你想查看哪一个魔术的排行榜？" << endl;
                int t = chooseMode();
                if (t == 0) break;
                showLeaderboardForTrick(mgr, t - 1);
                char be = ' ';
                while (be != 'b' && be != 'e') {
                    cout << "\n(b)切换其他排行榜 / (e)返回主菜单 (b/e)：";
                    string beStr; cin >> beStr;
                    if (beStr == "b" || beStr == "B") be = 'b';
                    else if (beStr == "e" || beStr == "E") be = 'e';
                    else cout << "请输入b或e。\n";
                }
                if (be == 'e') lbRunning = false;
            }
            break;
        }

        case 4: // 切换玩家
            cout << "输入新玩家名称：";
            cin >> playerName;
            mgr.loadFromFile();
            cout << "已切换玩家：" << playerName << endl;
            break;

        case 5: { // 清空当前玩家全部数据
            char cf = ' ';
            while (cf != 'y' && cf != 'n') {
                cout << "确定要清空玩家 \"" << playerName << "\" 的所有数据吗？(y/n)：";
                cin >> cf;
                if (cin.fail()) { cin.clear(); cin.ignore(10000, '\n'); cf = ' '; }
                else if (cf != 'y' && cf != 'n') cout << "请输入y或n\n";
            }
            if (cf == 'y') {
                mgr.loadFromFile();
                mgr.removeByPrefix(playerName + "_");
                mgr.saveToFile();
                // 删除属于该玩家的进度存档status.dat
                GameState st;
                if (st.loadStatus() && st.playerName == playerName) {
                    std::remove("status.dat");
                }
                cout << "玩家 \"" << playerName << "\" 的所有数据已清空。" << endl;
                // 输入新玩家名称
                cout << "请输入新玩家名称：";
                cin >> playerName;
                mgr.loadFromFile();
                cout << "已切换玩家：" << playerName << endl;
            }
            break;
        }

        case 6: // 退出程序
            programRunning = false;
            break;
        }
    }

    cout << "\n再见，" << playerName << "！" << endl;
    return 0;
}