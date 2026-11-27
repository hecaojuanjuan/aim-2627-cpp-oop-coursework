# AIM 2627 C++ OOP Coursework 02

仓库拣货机器人任务分配系统。完整任务规格见 [Problem.pdf](Problem.pdf)。

```bash
cmake -S . -B build
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/debug_task
```

## 修改范围

- 可以修改：`include/`、`src/`、`README.md`、`docs/`。
- 不要修改：`tests/`、`tools/`、`.github/`、`CMakeLists.txt`、`Problem.pdf`。
- `src/debug/main.cpp` 是 Q4 的独立调试任务；不要通过绕开缺陷的输出方式得分。

## ROS 2 演示

ROS 2 部分在 `ros2_ws/` 中独立构建，复用 `include/` 和 `src/` 的核心实现。课程使用 ROS 2 Jazzy，演示不依赖硬件。命令见题面 Q2。

## 文档交付

- [构建、运行与验收](docs/README.md)
- [核心设计与调试记录](docs/DESIGN.md)

## Agent 会话归档

允许并鼓励合理使用 AI 辅助开发，但必须保留可核对的过程记录。参照 Python CW 与 C++ Assessment 01，本作业使用 Agent Session Commit（AgentLedger）v0.1.5。

在个人学生仓库根目录配置，不要在教师完整目录或其他项目中安装：

```bash
python -m venv .venv-agent-session-commit
source .venv-agent-session-commit/bin/activate
python -m pip install --index-url https://pypi.org/simple 'agent-session-commit[pre-commit]==0.1.5'
agent-session-commit install --pre-commit
agent-session-commit status
```

每次正常 `git commit` 后，post-commit hook 会把新增 AI 会话打包到 `.agent-sessions/bundles/` 并 amend 到同一提交。`.agent-sessions/bundles/` 必须提交；`.agent-sessions/source/` 与 `.venv-agent-session-commit/` 已忽略。没有使用 AI 时，在 README 末尾明确声明并提供开发记录。

提交前检查：

```bash
git rev-parse HEAD
git show --stat HEAD -- .agent-sessions/
```

## AI 使用与开发过程

本次使用 OpenAI Codex 阅读规格、实现调度核心、修复旧控制器、编写文档和运行验证。按课程的修改范围沿用模板提供的 ROS 2 接入层和 CI 脚本。修正 ROS 数量解析和摘要目标名需要改动模板文件，这两项改动未纳入提交。补充边界用例通过仓库外的临时驱动运行。

在干净的本地构建目录执行了 `tools/check.sh`、公开测试、演示程序和结构检查。调试程序在模板版本复现 `S1 no -1 yes 0`，修复后实际输出为 `S1 no 5 yes 0`。补充测试覆盖库存不足、库存恰好耗尽、跳过忙碌站点、非法数量、库存策略平局和完成订单不匹配。在 Ubuntu 24.04 与 ROS 2 Jazzy 上核对了终端和话题的六条输出，以及两个节点自动退出。

本次归档位于 `.agent-sessions/bundles/`。Codex 会话从临时工作区开始，因此用 Agent Session Commit v0.1.5 的 Custom 来源归档了本次作业的可见对话摘录和验证记录。归档是经过筛选的会话导出，覆盖作业请求、开发步骤和测试结果。
