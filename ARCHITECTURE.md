# System Architecture

本文档描述 **Witcher 3 Next-Gen External Trainer (v2.0)** 的当前系统架构、模块边界、线程模型以及面向 v3.0 的演进蓝图。

## 1. 高层组件拓扑（Current vs Target）

```mermaid
flowchart LR
    subgraph Trainer["Trainer Process (Win32 x64)"]
        UI["UI Layer\n(Owner-Draw Win32 + GDI+)"]
        DB["Static Catalog\n(database.h: 361 Items / 70 NPCs)"]
        MEM["Persistence\n(trainer_memory*.ini)"]
        SCAN["Process Scanner\n(WM_TIMER 2000ms)"]
        BRIDGE["Command Bridge\n(SendInput / Clipboard)"]
        INI["Config Patcher\n(general.ini)"]
    end

    subgraph Target["Target Process (witcher3.exe)"]
        WIN["Main Window\n(DX11 / DX12)"]
        CON["REDengine 3\nDebug Console"]
    end

    UI --> DB
    UI --> MEM
    UI --> BRIDGE
    UI --> INI
    SCAN -->|CreateToolhelp32Snapshot\nEnumWindows| WIN
    BRIDGE -->|AttachThreadInput\nSetForegroundWindow\nSendInput| WIN
    WIN --> CON
    INI -.->|DBGConsoleOn=true| CON
```

## 2. 模块职责与代码定位

| 模块 | 当前归属 | 核心职责 | 已知架构瓶颈 |
|---|---|---|---|
| 渲染与控件层 | `main.cpp` (`BuildUI`, `DrawOwnerControl`, `WndProc`) | 暗黑猎魔人主题、自绘胶囊开关、圆角卡片、ListView 图鉴 | 硬编码像素布局（#3）、无双缓冲、主线程同步 GDI+ 裁剪（#6） |
| 资产管线 | `build_v2_installer.py` + `*_atlas.png` | 128×128 瓦片图集生成与运行时裁剪 | 仅程序化几何占位图（#6）、与 `main.cpp` 版本分裂（#9） |
| 进程探测器 | `main.cpp` (`ScanForWitcher3`) | 轮询 `witcher3.exe` 进程、DX11/12 识别、内存读取 | 无法区分主菜单与实机存档，导致 `autoRestore` 误触（#5） |
| 命令桥接层 | `main.cpp` (`ExecuteCommandsInGame`) | 抢焦点并模拟按键输入控制台命令 | UI 主线程 `Sleep` 阻塞（#2）、IME 吞字、无状态回读（#1/#4） |
| 数据与持久化 | `database.h` + `SaveMemory`/`ImportCsvToDb` | 内置物品/NPC 库、3 槽位记忆、CSV 导入 | 裸文本序列化易破坏、CSV 不支持 RFC 4180 与动态分类（#7） |

## 3. 线程模型现状与风险

当前系统为**严格单线程 STA（Single-Threaded Apartment）架构**：
- UI 消息循环（`GetMessageW` / `DispatchMessageW`）、定时器轮询（`ID_TIMER_SCAN`）、GDI+ 图像裁剪、文件 I/O 与长达数秒的 `Sleep()` 序列全部执行于同一线程。
- 演进方向：拆分出 `UI Thread`、`GameMonitor Thread`、`CommandDispatcher Worker` 与 `AssetLoader Pool`，并通过抽象接口 `IGameBridge` 解耦业务层与 Win32 表现层（详见 #2、#10 与 [RFC-0001](docs/RFC-0001-redengine3-ipc.md)）。

## 4. 技术债登记表（Technical Debt Register）

| ID | 领域 | 优先级 | 关联 Issue | 目标里程碑 |
|---|---|---|---|---|
| TD-01 | 脱离键盘宏，引入无焦点 IPC/状态读取 | P0 | #1 | v3.0 |
| TD-02 | 命令发送异步化与急停取消机制 | P0 | #2 | v2.1 |
| TD-03 | Per-Monitor V2 高 DPI 与流式布局 | P1 | #3 | v2.1 |
| TD-04 | IME 隔离与剪贴板全格式事务还原 | P1 | #4 | v2.1 |
| TD-05 | 游戏运行态状态机与路径解析加固 | P1 | #5 | v2.1 |
| TD-06 | 真实贴图提取管线与虚拟 ListView | P2 | #6 | v3.0 |
| TD-07 | 仓库去 zip 化与可复现 CMake/CI 流水线 | P0 | #9 | v2.1 |
| TD-08 | Win32 解耦与自动化单元测试门禁 | P1 | #10 | v2.1 |
