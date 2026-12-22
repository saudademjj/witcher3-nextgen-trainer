# Security Policy

## 1. 支持版本（Supported Versions）

| 版本线 | 支持状态 | 安全补丁周期 |
|---|---|---|
| `v2.x`（当前主线） | :white_check_mark: 受支持 | 持续维护 |
| `v1.x` 及更早版本 | :x: 已停止支持（EOL） | 不再提供修复 |

## 2. 威胁模型与安全边界（Threat Model）

鉴于本项目属于针对本地游戏进程（`witcher3.exe`）的外部交互工具，其核心信任边界定义如下：

1. **最小权限原则（Principle of Least Privilege）**
   - 安装程序与主程序默认运行于标准用户权限（`asInvoker` / `RequestExecutionLevel user`），非必要不请求 UAC 提权。
   - 严禁引入任何网络通信依赖（`WS2_32`、`WinINet`、`WinHTTP`），确保离线零遥测、零外联。
2. **进程与输入隔离风险（UIPI & Input Injection）**
   - 当前 `SendInput` 按键注入链路存在“焦点竞态”风险：若发送期间前台窗口切换为终端、编辑器或浏览器，注入字符可能产生非预期操作。任何对输入桥接的改动均须验证前台窗口 PID 与窗口类名白名单。
   - 剪贴板传输模式不得泄露或破坏用户剪贴板中的敏感数据。
3. **供应链与第三方 CSV / 配置文件输入（Untrusted Input）**
   - 外部导入的 `.csv` 与 `trainer_memory*.ini` 必须视为不可信输入，须防范控制台命令注入（如恶意闭合单引号拼接多条指令）、路径遍历及缓冲区越界。
   - 禁止通过仓库直接分发未经可复现 CI 产出的二进制文件。

## 3. 漏洞披露流程（Vulnerability Disclosure）

如你发现本项目的安全隐患（包括但不限于任意文件覆盖、特权提升、`general.ini` 符号链接劫持、命令注入或供应链篡改），**请勿直接公开提交 Issue**，请通过 GitHub Security Advisories 私密上报。

### 响应与处置 SLA（基于 CVSS v3.1）

| 严重等级 | CVSS 评分范围 | 确认响应时间 | 修复与公告目标 |
|---|---|---|---|
| **Critical（严重）** | `9.0 – 10.0` | 24 小时内 | 7 天内发布热修 |
| **High（高危）** | `7.0 – 8.9` | 48 小时内 | 14 天内发布补丁 |
| **Medium（中危）** | `4.0 – 6.9` | 5 个工作日 | 随下一个次版本发布 |
| **Low（低危）** | `0.1 – 3.9` | 10 个工作日 | 纳入常规迭代排期 |

我们遵循 **90 天协调披露（Coordinated Disclosure）** 惯例，并在修复发布后于 Release Notes 中向报告者致谢。
