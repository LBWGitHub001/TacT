# TacT 2.0 教程改版验收摘要

Git 基线：`da9692e4e448ee60e00ba8bc2613ea90dc68bfab`（`v2.0`）。未提交、未推送。

真人试学状态：**待真人试学**。评分建议与试学结果分开，未编造人数或放行结论。

## 可打开的页面

本地打开，或在 `docs/api` 下 `python3 -m http.server`：

- 首页：[docs/api/learn/index.html](../../api/learn/index.html)
- 第 03 课：[docs/api/learn/03-wakeup.html](../../api/learn/03-wakeup.html)
- 结课：[docs/api/learn/12-replay.html](../../api/learn/12-replay.html)
- 结课预览：[docs/api/learn/preview.html](../../api/learn/preview.html)
- 故障索引：[docs/api/learn/faults/index.html](../../api/learn/faults/index.html)
- 映射：[docs/api/learn/mapping.html](../../api/learn/mapping.html)
- 本报告：[docs/learn/reports/acceptance.md](acceptance.md)

## 复现命令

```bash
# 零硬件基础构建（无 YAML）
cmake -S . -B build/learn-basic \
  -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF \
  -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF
cmake --build build/learn-basic --parallel 4
./build/learn-basic/examples/learn_01_first_run --fast
./build/learn-basic/examples/learn_03_wakeup --fast --group=A
./build/learn-basic/examples/learn_03_wakeup --fast --group=B
./build/learn-basic/examples/learn_12_replay --fast

# 全功能 Debug + 测试
cmake -S . -B build/learn-debug \
  -DCMAKE_BUILD_TYPE=Debug -DTACT_BUILD_EXAMPLES=ON \
  -DTACT_BUILD_TESTS=ON -DTACT_WITH_YAML=ON \
  -DTACT_DIAGNOSTICS=DEBUG -DTACT_RUNTIME_STATS=ON \
  -DTACT_VIEW_STRUCT=ON
cmake --build build/learn-debug --parallel 4
ctest --test-dir build/learn-debug --output-on-failure --timeout 60 -j 4
ctest --test-dir build/learn-debug -L tutorial --output-on-failure --no-tests=error
python3 -B tact/tools/doctor.py check
python3 -B tests/tutorial_sources_test.py
python3 -B tools/sync_api_docs.py
python3 -B tools/verify_tutorials.py --build-dir build/learn-debug --json artifacts/v-all.json
```

## V01–V14

| ID | 结果 | 证据 |
|---|---|---|
| V01 | 通过 | 12 主课 + 8 实验 + 4 快照，原 01–37 均已映射，无占位页 |
| V02 | 通过 | 先修/下一课/HTML 链接可解析 |
| V03 | 通过 | `data-source` 去标签后与源文件一致且有高亮 |
| V04 | 通过 | 连续 `sync_api_docs.py` 两次，learn 产物哈希不变 |
| V05 | 通过 | `learn_01_first_run --fast` 退出 0，日志含 `ticks=` |
| V06 | 通过 | 12 主课 + 4 快照默认与 `--fast` 均退出 0（约 63 s） |
| V07 | 通过 | A `pause_runs=19`，B `pause_runs=0` |
| V08 | 通过 | 反向流水线 `init_source=1`，`--feedback` 与 `--isolate` 通过 |
| V09 | 通过 | `examples/learn/02_wiring/broken.cpp` 命中 `[TACT-E1005]` |
| V10 | 通过 | 第 11 课说明 W2002/W2005 与教学阈值 40 ms |
| V11 | 通过 | 42→10；43/44 无效；`dedup id=44`；`--variant`；`--cut` 退出 |
| V12 | 通过 | 离线 HTML/CSS/JS；浏览器 1440/375 与禁用脚本见下 |
| V13 | 通过 | 故意改内嵌源码与死链后验收非零，恢复后通过 |
| V14 | 通过 | `cmake-build-debug`：`learn_01_first_run`、`tutorial_embedded_sources`、`compile_fail_learn_payload` 与五个 `project_*` 已登记；`ctest -L tutorial` 55/55 |

说明：在 `TACT_BUILD_TESTS=OFF` 的 `build/learn-fast` 上跑 V14 会因未登记测试而失败。V14 以 `build/learn-debug` 为准。

原始 JSON：`artifacts/v-runtime.json`、`artifacts/v04.json`、`artifacts/v13.json`、`artifacts/v14.json`。

## 编译错误与运行期告警

编译期（`clang++ -std=c++20 -I. -fsyntax-only examples/learn/02_wiring/broken.cpp`）：

```
[TACT-E1005] 两端载荷类型不同
```

完整日志：`artifacts/e1005.log`。缺失 Depends：`artifacts/e-depends.log`（`Application 缺少 Depends 声明的组件`）。修复版 `learn_02_wiring` / `learn_05_assembly` 运行通过。

运行期：

```
./build/learn-fast/examples/learn_11_timeout --fast --slow
[TACT-W2002] run 连续三次超过 run_budget: learn_11_timeout::Detector

./build/learn-fast/examples/learn_11_timeout --fast --delivery --slow
[TACT-W2005] 可靠交付仍在等待 take: Command

./build/learn-fast/examples/learn_11_timeout --fast
# 标准错误为空，告警消失（阈值未改）
```

未绑定句柄：`learn_08_pose --fast --unbound` 打印 `[TACT-E4009]`。E4007 未作为现有能力展示。

## 默认与快速模式

| 目标 | `--fast` | 默认 |
|---|---|---|
| `learn_01_first_run` | 约 2.0 s，`ticks=2` 后退出 0 | 约 10.0 s，`ticks=10` 后退出 0 |
| 主课 02–12 与快照 1–4 | 保留关键事件，退出 0 | V06 全部退出 0 |

YAML 实验 `learn_lab_b_params` 仅在 `TACT_WITH_YAML=ON` 时构建；基础模式目录中不存在该目标。

## 浏览器（V12 扩展）

真实浏览器打开 `http://127.0.0.1:8765/learn/`（`docs/api` 静态服务）：

- 1440 px：三栏（路线 / 正文 / 本页目录），截图 `artifacts/v12-index-1440.png`、`artifacts/v12-03-1440.png`
- 375 px：单栏 +「目录」按钮，截图 `artifacts/v12-03-375.png`
- 搜索「E1005」可定位到故障页、第 02 课和 `Diagnostics.html#TACT-E1005`（子目录页链接相对于 `docs.js`）
- 键盘 Tab 可进入页内控件
- 拦截 `*.js` 后正文、命令、结构图、高亮源码和导航仍可读

## CTest 与生成一致性

- `-L tutorial`：55 passed（learn + projects，无 `lesson_*`）
- `tutorial_embedded_sources` 通过
- `compile_fail_learn_payload` 检查 E1005
- `python3 -B tools/sync_api_docs.py` 连续两次无差异
- `git diff --check` 无空白错误

## 未完成项

- 真人试学：待委托人授权后进行；材料在 `docs/learn/trial/`
- 未发布网站、未推送远程、未创建 Git 提交
- 结构图 PDF 是否全部写出取决于 `dot`；本机 PNG+JSON 已生成
- `build/learn-fast` 未开 CTest，不能单独作为 V14 证据

## 完成范围

教程入口只保留 learn：12 节主课、8 个选修、4 个快照、故障索引，以及五个跨领域系统示例。原 Tutorial01–37 与 `lesson_*` 已删除。
