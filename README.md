# 巫师3：狂猎 次世代重制版 (v4.04) 外部图鉴修改器 v2.0

一款纯外部独立运行的 Windows 64 位原生 C++ 修改器与物品/BOSS 批量生成控制台，不向游戏目录注入 Mod 文件，通过自动连接 `witcher3.exe`（支持 DX11 / DX12）实现各项开关控制与批量生成。

## 核心特性
- **标准 Windows 安装包**：运行 `Witcher3_NextGen_Trainer_Setup_v2.0.exe` 即可按中文向导安装，自动创建桌面/开始菜单快捷方式与系统卸载程序。
- **暗黑猎魔人 UI**：支持 Windows 10/11 暗黑标题栏、圆角卡片、滑动胶囊开关与高对比度暗色列表。
- **全图鉴可视化配图**：内置 **361 项物品装备**（次世代 4.04 遗忘的狼/西境白虎/百花谷、全学派全等级套装、传奇剑、28 种煎药、魔药炸弹、符文染色与昆特牌）与 **70 项生物/BOSS**（狂猎三巨头、石之心与血与酒全核心 BOSS、怪物与 NPC），均配有列表缩略图与高清图鉴预览卡。
- **一键修改预设**：支持「一键爽玩神装模式」「一键战斗爽快（不无敌）」「一键满级富豪开局」「一键全部关闭还原」。
- **修改记忆中心**：自动持久化保存所有开关状态、数值与批量队列，提供 3 个自定义方案槽位，支持连接游戏后自动恢复上次开关。
- **扩展与自定义**：支持导入外部 CSV 扩展库（参考 `custom_items_example.csv`、`custom_npcs_example.csv`）以及直接执行任意控制台命令。

## 使用步骤
1. 下载并运行 `Witcher3_NextGen_Trainer_Setup_v2.0.exe` 完成安装。
2. 首次使用点击顶部 **「一键开启控制台(general.ini)」**（自动备份为 `general.ini.bak`），如游戏已在运行请重启一次游戏。
3. 进入游戏存档画面后，确认顶部显示 **「● 已连接 witcher3.exe」**，即可直接勾选开关或加入右侧批量队列一键生成。
4. 若游戏以管理员身份运行，请右键修改器快捷方式选择 **「以管理员身份运行」**。

## 自行编译（MinGW-w64 + NSIS）
```bash
x86_64-w64-mingw32-windres app.rc -O coff -o app.res
x86_64-w64-mingw32-g++ -O2 -std=c++17 -municode -mwindows -static -static-libgcc -static-libstdc++ main.cpp app.res -o Witcher3_NextGen_Trainer.exe -lcomctl32 -lcomdlg32 -lshell32 -lole32 -luuid -lgdiplus -lpsapi -ldwmapi
```
