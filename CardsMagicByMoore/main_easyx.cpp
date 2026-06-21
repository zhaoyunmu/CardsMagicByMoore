// ---- EasyX 图形界面版入口 ----
// 保留原始控制台入口 CardsMagicByMoore.cpp 不变，
// 本文件提供独立的 EasyX 图形界面启动点。
// 项目配置：选择 "EasyX" 配置或手动切换入口文件。

#include "EasyXUI.h"
#include <graphics.h>

int main() {
    EasyXUI ui;
    ui.init();
    ui.runMainLoop();
    return 0;
}
