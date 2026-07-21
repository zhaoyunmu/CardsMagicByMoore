# CardsMagicByMoore 🃏

**纸牌魔术互动程序 — C++ 实现，控制台 + EasyX 图形双版本**

一款使用 C++ 编写的交互式纸牌魔术程序，集成了 **5 种经典纸牌魔术**，支持玩家数据管理、存档读档与排行榜记录。提供纯控制台终端版与 [EasyX](https://easyx.cn) 图形界面版两种游玩方式。

---

## ✨ 功能特色

- **5 种经典纸牌魔术** — 15 张牌、21 张牌、27 张牌、好运留下、我是魔术师
- **双版本支持** — 控制台终端版（轻量快速）+ EasyX 图形版（视觉沉浸）
- **玩家系统** — 多玩家支持，自定义昵称
- **存档/读档** — 支持游戏进度二进制序列化（兼容 V1~V5 版本）
- **排行榜** — 各魔术独立排行，追踪最佳成绩
- **暂停菜单** — 游戏内随时暂停，支持保存继续、保存退出等功能
- **计分系统** — 猜对加分、连续猜对记录、游玩统计

---

## 🎩 魔术一览

| 魔术名称 | 文件 | 说明 |
|---------|------|------|
| **15 张牌魔术** | `FifteenCardTrick` | 经典 15 张牌选牌猜牌魔术 |
| **21 张牌魔术** | `TwentyOneCardTrick` | 经典三叠发牌猜牌，共 3 轮 |
| **27 张牌魔术** | `TwentySevenCardTrick` | 三叠发牌猜牌进阶版，共 3 轮 |
| **好运留下魔术** | `LuckyStayTrick` | 8 张牌多步骤交互，融入姓名长度 / 性别等观众信息 |
| **我是魔术师魔术** | `IMMagician` | 21 张牌计时猜牌，公式化三叠合并，挑战反应速度 |

---

## 🖥️ 图形界面预览

EasyX 图形版特性：

- **960×640** 窗口，绿色桌垫主题配色（深绿/浅绿/金色）
- 自定义按钮、模态对话框、输入框控件
- 卡牌正反面静态绘制（红/黑花色 + 点数）
- 主菜单 → 选择魔术 → 游玩 → 排行榜 → 玩家统计 完整流程

![主菜单](screenshots/menu.png)
![游戏画面](screenshots/playing.png)

---

## 📁 项目结构

```
CardsMagicByMoore/
├── CardsMagicByMoore.cpp        # 控制台版主入口（主菜单循环、玩家管理）
├── main_easyx.cpp               # EasyX 图形版主入口
│
├── Card.h / Card.cpp            # 纸牌核心类（花色、点数范型）
├── Deck.h / Deck.cpp            # 牌堆容器类
│
├── MagicTrick.h / MagicTrick.cpp       # 魔术抽象基类（多态接口）
├── ClassicCardTrick.h / ClassicCardTrick.cpp   # 经典三叠猜牌魔术基类
├── FifteenCardTrick.h / FifteenCardTrick.cpp   # 15 张牌魔术
├── TwentyOneCardTrick.h / TwentyOneCardTrick.cpp   # 21 张牌魔术
├── TwentySevenCardTrick.h / TwentySevenCardTrick.cpp # 27 张牌魔术
├── LuckyStayTrick.h / LuckyStayTrick.cpp     # 好运留下魔术
├── IMMagician.h / IMMagician.cpp             # 我是魔术师魔术
│
├── GameState.h / GameState.cpp     # 存档数据结构（二进制序列化）
├── SaveManager.h / SaveManager.cpp # 存档管理器（多玩家、多魔术）
│
├── EasyXUI.h / EasyXUI.cpp             # 图形界面主框架
├── EasyXGameScreen.h / EasyXGameScreen.cpp     # 游戏画面管理
├── EasyXClassicTrick.h / EasyXClassicTrick.cpp # 经典魔术图形渲染
├── EasyXLuckyStayTrick.h / EasyXLuckyStayTrick.cpp # 好运留下图形版
├── EasyXIMMagician.h / EasyXIMMagician.cpp       # 我是魔术师图形版
│
├── CardsMagicByMoore.sln         # Visual Studio 解决方案文件
├── CardsMagicByMoore.vcxproj     # 项目配置
│
└── button_click.wav / card_slap.wav  # 音效资源
```

### 架构设计

```
MagicTrick（抽象基类）
├── ClassicCardTrick（经典三叠猜牌）
│   ├── FifteenCardTrick     # 15 张牌
│   ├── TwentyOneCardTrick   # 21 张牌
│   └── TwentySevenCardTrick # 27 张牌
├── LuckyStayTrick           # 好运留下（自定义 run() 流程）
└── IMMagician               # 我是魔术师（自定义 run() + 计时）
```

利用 C++ **多态**特性，所有魔术统一通过 `MagicTrick` 接口调用。每种魔术可自定 `run()` 流程，同时共用基类的暂停菜单、计分、存档接口。

---

## 🔧 环境要求

| 组件 | 要求 |
|------|------|
| 编译器 | Visual Studio 2022（推荐）或 MSVC |
| 图形库 | [EasyX](https://easyx.cn)（仅图形版需要） |
| 系统 | Windows 7+ |

---

## 🚀 编译与运行

### 方式一：控制台版

1. 用 Visual Studio 打开 `CardsMagicByMoore.sln`
2. 在解决方案资源管理器中，右键 `CardsMagicByMoore.cpp` → **设为入口文件**
3. 按 `Ctrl + F5` 编译运行

### 方式二：EasyX 图形版

1. 安装 [EasyX 图形库](https://easyx.cn/downloads/)
2. 用 Visual Studio 打开 `CardsMagicByMoore.sln`
3. 在解决方案资源管理器中，右键 `main_easyx.cpp` → **设为入口文件**
4. 项目属性 → 链接器 → 附加依赖项 中添加 `graphics.lib`
5. 按 `Ctrl + F5` 编译运行

> **提示：** 也可以在解决方案配置管理器中创建独立的 "EasyX" 配置，分别维护两种入口文件。

---

## 🎮 使用说明

### 控制台版
```
========== 主菜单 ==========
  1. 新游戏
  2. 读取存档
  3. 排行榜
  4. 切换玩家
  5. 清空玩家数据
  6. 退出程序
```

游戏过程中按 `p` 键打开暂停菜单：
```
[0] 继续游戏
[1] 保存并继续
[2] 保存并退出
[3] 不保存直接退出
[4] 重新开始
```

### EasyX 图形版
图形化菜单导航，鼠标点击操作，暂停菜单与对话框保持一致功能。

---

## 💾 存档系统

- 存档文件：`MagicTrickLog.dat`（二进制格式）
- 临时状态：`status.dat`（游戏内进度快照）
- 支持多玩家独立存档
- 二进制格式标识头 `0x47414D45`（"GAME"），版本号控制向下兼容
- 已演进 5 个版本（V1~V5），分别加入洗牌计数、隐藏卡牌、计时等字段

---

## 📊 数据统计

每局游戏追踪：
- 当前得分（猜对 +10，猜错 -5）
- 连续猜对次数
- 洗牌总次数
- 游玩局数
- 我是魔术师魔术额外记录用时秒数

排行榜按**得分排序**，每种魔术独立排行。

---

## 👤 关于作者

- **Moore** ([zhaoyunmu](https://github.com/zhaoyunmu))
- 个人 C++ 学习项目 — 面向对象设计实践

---

## 📄 许可

本项目仅供学习交流使用。
