# TacT 2.0 教程改版 P0 基线

记录于实施开始时。参考提交为 da9692e；实际实现以当前工作区代码为准。

## Git

- 分支：`v2.0`（跟踪 `origin/v2.0`，超前 2 个提交）
- HEAD：`da9692e4e448ee60e00ba8bc2613ea90dc68bfab`
- `AGENTS.md`：仓库中不存在
- 开始时未提交改动：仅未跟踪 `docs/CoursePlan-v2.md`、`docs/TacT-2.0-Tutorial-Redesign-Prompt.md`
- 实施约束：不清理上述文件，不提交 Git，不推送远程

## 工具链

- 编译器：Apple clang 21.0.0（clang-2100.4.1.1），目标 arm64-apple-darwin27.3.0
- CMake：4.2.2
- Python：系统 `python3` 为 3.9.6；CMake 探测到 Homebrew Python 3.15.2
- Ninja：未安装（使用 Unix Makefiles）
- Graphviz：`dot` 16.1.2
- yaml-cpp：本机 pkg-config 报告 0.9.0
- 已有构建：`cmake-build-debug`，`ctest -N` 登记 **290** 个测试（含 37 个 `lesson_*`、`compile_fail_tutorial_*`、`tutorial_embedded_sources`）

## 已有能力

- 37 课可执行示例，`tact_lesson` 注册，CTest 标签 `tutorial`，一律 `--fast`
- 第 29、30 课 `broken.cpp` 仅作 compile-fail 负例
- 文档入口 `docs/api/Tutorials.html` 与 `Tutorial01.html`–`Tutorial37.html`
- `python3 -B tools/sync_api_docs.py` 按代码块出现顺序同步源码并刷新搜索
- `tests/tutorial_sources_test.py` 核对内嵌源码与磁盘文件一致
- `tact/tools/doctor.py check` 只核对诊断目录与源码引用
- `struct_for_view()` 导出 JSON；`TACT_VIEW_STRUCT` 可渲染 DOT/PNG/PDF
- `TACT_RUNTIME_STATS` 记录发布、不同版本消费和跳过

## 拟新增

- `docs/api/learn/` 新课程入口（不覆盖 Tutorial01–37）
- `examples/learn/` 新主课、快照、实验与故障复现
- `docs/learn/catalog.json` 机器可读课程清单
- 按文件名绑定的文档同步、离线搜索与进度
- `tools/verify_tutorials.py`（V01–V14）

## 诊断限制（不得写成现有能力）

- `TACT-E4007`：覆盖矩阵标明尚无独立编号检测
- 空槽 `value()` 抛普通 `logic_error`；未绑定句柄为 `TACT-E4009`
- `TACT-W2004` 需要 `TACT_RUNTIME_STATS=ON`

P0 原始构建与测试的退出码、失败摘要写入 [reports/p0-build.md](reports/p0-build.md)。
