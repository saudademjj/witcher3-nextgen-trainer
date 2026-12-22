# Contributing to Witcher 3 Next-Gen External Trainer

感谢你关注并参与本项目的工程化建设。为保证项目在 Windows 10/11（x64）与《巫师3：狂猎》次世代重制版（v4.04 DX11 / DX12）环境下的长期稳定性、安全性与可维护性，所有贡献均须遵循本指南。

## 1. 行为准则与开发治理模型

本项目采用 **RFC 驱动 + 双人评审（Two-Reviewer Approval）** 的治理流程：

- **Trivial 变更**（文档错别字、单条 Item ID 校对）：需至少 1 名 Maintainer 批准并通过 CI 门禁。
- **Standard 变更**（Bug 修复、UI 布局调整、非破坏性功能增强）：需关联对应 Issue、补充单元测试并获得 1 名 Core Maintainer 批准。
- **Architectural / Breaking 变更**（引入内存扫描/IPC、修改 `trainer_memory*.ini` 持久化 Schema、变更 DX11/DX12 交互模型）：**必须先提交 RFC 提案**（存放于 `docs/RFC-XXXX-*.md`），经架构评审组讨论定稿并标记为 `Accepted` 后方可进入编码阶段。

## 2. 分支策略与提交规范

### 2.1 分支命名
- `feat/<issue-id>-<short-desc>`：新功能开发
- `fix/<issue-id>-<short-desc>`：缺陷修复
- `refactor/<scope>`：重构（严禁混杂功能行为变更）
- `rfc/<rfc-number>-<slug>`：架构提案文档

### 2.2 Conventional Commits & DCO 签署
所有 Commit 必须符合 [Conventional Commits 1.0.0](https://www.conventionalcommits.org/) 规范，并包含 `Signed-off-by`（Developer Certificate of Origin）：

```text
<type>(<scope>): <subject>

<body>

Refs: #<issue-number>
Signed-off-by: Your Name <your.email@example.com>
```

允许的 `<type>` 仅限：`feat`、`fix`、`docs`、`style`、`refactor`、`perf`、`test`、`build`、`ci`、`chore`、`revert`。

> **禁止事项**：
> - 严禁将源码压缩为 `.zip` 提交至仓库（参考 #9）。
> - 严禁提交未签名的预编译 `.exe` / `.dll` 二进制产物至 Git 历史。
> - 严禁在构建脚本或 NSIS 配置文件中硬编码本机或容器绝对路径（例如 `/working_dir/...`）。

## 3. 代码质量与兼容性要求

1. **C++ 标准**：严格遵循 C++17，开启 `-Wall -Wextra -Wpedantic -Werror`（MinGW-w64）或 `/W4 /WX`（MSVC）。
2. **Win32 资源安全**：所有 GDI/GDI+ 句柄（`HBRUSH`、`HPEN`、`HFONT`、`HBITMAP`、`HIMAGELIST`）与内核句柄（`HANDLE`）必须通过 RAII 包装管理，禁止裸指针/裸句柄泄漏。
3. **高 DPI 合规**：所有 UI 变更必须在 `100%`、`125%`、`150%`、`200%` 缩放比例下通过 `Per-Monitor V2` 验证，且支持多显示器跨 DPI 拖动。
4. **线程安全**：严禁在 `WndProc` UI 主线程调用 `Sleep()` 或执行任何阻塞 I/O、进程枚举与按键发送。
5. **向后兼容**：`trainer_memory*.ini` 与自定义扩展 CSV 格式须遵守语义化版本（SemVer），升级配置结构时必须提供无损自动迁移逻辑。

## 4. Pull Request 评审 SLA

| PR 规模（变更行数） | 首次响应目标 | 评审周期目标 | 必备审查项 |
|---|---|---|---|
| XS / S（< 100 行） | 24 小时内 | 2 个工作日 | CI 全绿 + 边界单测 |
| M（100 ~ 400 行） | 48 小时内 | 5 个工作日 | CI + 威胁建模核查 |
| L / XL（> 400 行） | 建议拆分 | 需附 RFC | 架构评审 + 实机 DX11/DX12 验收 |

## 5. 发布管理（Release Engineering）

正式版本仅由维护者通过签署的 Git Tag（`vX.Y.Z`）触发自动化 CI 发布至 GitHub Releases，并强制附带：
- `SHA256SUMS.txt` 校验清单
- 可复现构建元数据（编译器版本、Commit SHA、NSIS 版本）
- 完整的 Changelog 与升级迁移说明
