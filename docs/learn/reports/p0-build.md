# P0 原始构建记录

记录于教程改版实施期间。参考提交 `da9692e4e448ee60e00ba8bc2613ea90dc68bfab`。

## 仓库

```
git rev-parse HEAD
da9692e4e448ee60e00ba8bc2613ea90dc68bfab
```

- 分支：`v2.0`，相对 `origin/v2.0` 超前 2 个提交（实施开始时）
- `AGENTS.md`：不存在
- 开始时未跟踪：`docs/CoursePlan-v2.md`、`docs/TacT-2.0-Tutorial-Redesign-Prompt.md`（保留，未清理）
- 实施约束：不提交 Git、不推送

## 工具链

- Apple clang 21.0.0（clang-2100.4.1.1）
- CMake 4.2.2
- 系统 python3 3.9.6；CMake 探测 Homebrew Python 3.15.2
- Graphviz `dot` 16.1.2
- yaml-cpp 0.9.0（本机）
- 无 Ninja

## 开始时已有构建

`cmake-build-debug` 当时 `ctest -N` 登记 **290** 个测试（含 37 个 `lesson_*`）。实施结束时该目录若被后续配置刷新，不得当作改版前基线。

## 对照：改版后全新构建

| 目录 | 配置 | 结果 |
|---|---|---|
| `build/learn-basic` | `TACT_WITH_YAML=OFF` `TACT_BUILD_TESTS=OFF` `TACT_VIEW_STRUCT=OFF` | 构建成功；无 `learn_lab_b_params`；主课与快照可运行 |
| `build/learn-fast` | YAML ON，STATS ON，TESTS OFF | 主课/快照/实验 `--fast` 实测 |
| `build/learn-debug` | Debug + TESTS ON + YAML ON + STATS ON + VIEW_STRUCT ON | `ctest -N` **344**；全量 `ctest` **344/344 通过**；`-L tutorial` **81/81 通过** |

结构图：`build/learn-debug/struct/` 同时有 JSON 与 PNG（本机 `dot` 可用）。Doctor：`python3 -B tact/tools/doctor.py check` 退出码 0。

P0 未把依赖下载失败记为负例。未硬编码 290 作为验收阈值。
