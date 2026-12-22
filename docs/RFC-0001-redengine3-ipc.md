# RFC-0001: 面向 REDengine 3 的无焦点命令桥接与双向状态同步架构

- **RFC 编号**：RFC-0001
- **状态**：Draft（征求意见中）
- **追踪 Issue**：#1, #2, #5
- **目标版本**：v3.0.0
- **影响范围**：`IGameBridge`、进程监控状态机、UI 开关状态同步、记忆恢复引擎

---

## 1. 背景与动机（Motivation）

v2.0 版本采用「焦点劫持 + `SendInput` 键盘宏」的方式与《巫师3：狂猎》次世代重制版（v4.04）通信。该方案虽然实现了“零 Mod 注入”，但在生产级体验中暴露出以下结构性缺陷：

1. **单向盲发，状态必然失步**：`god`、`likeaboss` 等指令本质是 XOR 翻转操作。修改器无法感知游戏内实时状态，一旦读档、重启或玩家手动执行控制台命令，UI 胶囊开关与游戏真实状态即发生永久反转。
2. **焦点抢占与主线程阻塞**：每次执行均强行调用 `AttachThreadInput + SetForegroundWindow` 并同步 `Sleep()`，导致批量队列执行期间主界面假死，且与中文 IME、独占全屏、UIPI 权限隔离存在固有冲突。
3. **生命周期感知缺失**：进程存在即触发 `autoRestore`，在开场 Logo 与主菜单阶段频繁误触。

本 RFC 提出一套分层解耦的 **`IGameBridge` 插件化桥接架构**，将传输层与业务逻辑彻底分离，并定义面向 REDengine 3（DX11 / DX12）的双向状态同步协议与可靠性 SLO。

---

## 2. 非功能性指标与 SLO（Service Level Objectives）

| 指标项 | v2.0 现状（键盘宏） | v3.0 目标 SLO |
|---|---|---|
| 单条命令端到端延迟（P99） | ~350–500 ms（含焦点切换与 Sleep） | **< 15 ms**（无焦点模式） |
| 100 条批量队列 UI 帧率 | 0 FPS（主线程冻结 > 14 秒） | **>= 60 FPS**（全异步非阻塞） |
| 命令送达准确率（含中文 IME 环境） | 不可控（易吞引号/误触热键） | **>= 99.99%**（带回执 ACK） |
| 开关状态一致性（读档/切图后） | 无法保证（本地 INI 猜测） | **100% 最终一致**（同步周期 <= 500 ms） |
| 崩溃隔离（修改器异常退出） | 不影响游戏 | **零宿主崩溃**（只读探测 + 事务保护） |

---

## 3. 系统架构与交互时序（Detailed Design）

### 3.1 抽象接口契约（`IGameBridge`）

```cpp
enum class GameLifecycleState {
    Disconnected,
    ProcessDetected,   // 进程启动，尚未创建渲染主窗口
    MainMenuOrLoading, // 主菜单 / 过场 / 读档中（禁止恢复开关）
    InWorldPlayable    // 实机可操作世界（允许命令下发与状态同步）
};

struct CommandReceipt {
    uint64_t requestId;
    bool accepted;
    int32_t errorCode;
    std::wstring diagnostic;
};

struct PlayerStateSnapshot {
    GameLifecycleState lifecycle;
    bool godMode;
    bool likeABoss;
    uint32_t crowns;
    uint32_t level;
    float vitality;
    float maxVitality;
    uint64_t timestampMs;
};

class IGameBridge {
public:
    virtual ~IGameBridge() = default;
    virtual bool Attach(DWORD pid, HWND mainHwnd) = 0;
    virtual void Detach() = 0;
    virtual PlayerStateSnapshot QueryState() = 0;
    virtual CommandReceipt ExecuteAsync(const std::wstring& cmd, std::stop_token st) = 0;
};
```

### 3.2 双后端降级策略（Graceful Degradation）

系统按优先级自动协商通信后端：
1. **Primary Backend（`RedEngineIpcBridge` / `AobReadBridge`）**：
   - 启动时通过 AOB（Array of Bytes）特征码扫描定位 v4.04 DX11 / DX12 进程中的状态结构与脚本执行入口，缓存于内存映射表，不依赖易碎的静态偏移。
   - 若用户启用可选的轻量 WS（WitcherScript）本地 Named Pipe / 共享内存桥接模块，则走全双工零焦点 IPC，支持逐条命令 ACK 回执。
2. **Fallback Backend（`HardenedInputBridge`）**：
   - 当游戏更新导致特征码签名失配，或用户显式勾选「纯外部只读模式」时，自动降级至加固版异步输入桥接（具备独立工作线程、IME 自动切英文、无损剪贴板快照还原与前台窗口白名单校验）。

### 3.3 异步执行与状态同步时序

```mermaid
sequenceDiagram
    autonumber
    participant UI as Win32 UI Thread
    participant Q as Async Command Queue
    participant SM as Lifecycle State Machine
    participant B as IGameBridge (Primary / Fallback)
    participant W3 as witcher3.exe (REDengine 3)

    loop Every 500ms (Background Monitor)
        SM->>B: QueryState()
        B->>W3: Read lifecycle & player snapshot
        W3-->>B: PlayerStateSnapshot
        B-->>SM: Snapshot (InWorldPlayable, godMode=false)
        SM-->>UI: PostMessage(WM_APP_STATE_SYNC)
    end

    UI->>Q: Enqueue(BatchCommands, CancellationToken)
    Q->>SM: Verify state == InWorldPlayable
    alt Not playable (MainMenu / Loading)
        SM-->>Q: Defer / Hold until InWorldPlayable
    else Playable
        Q->>B: ExecuteAsync(cmd, stop_token)
        B->>W3: Dispatch command (No Focus Steal)
        W3-->>B: Execution ACK
        B-->>Q: CommandReceipt(accepted=true)
        Q-->>UI: PostMessage(WM_APP_PROGRESS)
    end
```

---

## 4. 安全性与风险矩阵（Risk & Mitigation）

| 风险项 | 严重程度 | 缓解措施 |
|---|---|---|
| 游戏小版本补丁导致 AOB 特征码失效 | 高 | 启动时严格校验特征码唯一性（匹配数 != 1 即中止绑定），自动安全降级至 `HardenedInputBridge` 并上报诊断日志 |
| 杀毒软件对跨进程内存读取产生误报 | 中 | 严格遵循只读扫描（`PROCESS_VM_READ`），不执行远程代码注入，配合 GitHub Actions 可复现构建与 SHA-256 校验透明分发 |
| 读档瞬间状态读取遇到悬空指针 | 高 | 所有内存读取封装于 `SEH` / 边界校验与 `ReadProcessMemory` 返回值检查，结合状态机防抖窗口（稳定 >= 1500 ms 方可触发同步） |
| 管理员权限游戏导致访问被拒绝（`ERROR_ACCESS_DENIED`） | 中 | 捕获 `GetLastError() == 5` 后立即切入受限提示态，明确引导用户按需提权而非静默失败 |

---

## 5. 分阶段落地计划（Rollout & Rollback）

- **Phase 1（v2.1 — 解耦与降级层加固）**：抽象 `IGameBridge` 接口，完成异步工作线程、急停取消、IME 隔离与无损剪贴板（#2, #4, #10）。
- **Phase 2（v2.2 — 状态机与只读探测）**：实现 v4.04 DX11/DX12 只读状态快照与 `InWorldPlayable` 状态机，解决开关状态失步与主菜单误触（#1, #5）。
- **Phase 3（v3.0 — 无焦点执行与 HUD 联动）**：落地无焦点指令通道并与游戏内悬浮面板集成（#1, #8）。
- **回滚策略**：通过 `config.json` 中的 `bridge_mode: "auto" | "input_only"` 开关支持一键切回加固版输入桥接，无需降级客户端版本。

---

## 6. 备选方案评估（Alternatives Considered）

- **方案 A：维持纯 `SendInput` 键盘宏并继续微调 `Sleep` 毫秒数**
  - *否决原因*：无法从根本上解决状态单向盲发与跨机器帧率波动问题，维护成本随硬件差异指数级上升。
- **方案 B：直接内联硬编码全局内存偏移地址**
  - *否决原因*：DX11 与 DX12 二进制布局不同，且极易受 Steam/GOG/Epic 发行版差异影响，违背长期可维护性原则。
