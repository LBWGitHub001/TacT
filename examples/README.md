# TacT 示例

[项目教程 2.0](../docs/api/learn/index.html) · [构建说明](../README.md) · [系统设计手册](../docs/Guideline.md)

教程入口只有 [learn](learn/)。系统示例在 [projects](projects/)，按领域拆开，不是第 13–17 课。

```bash
cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON
cmake --build build --target learn_01_first_run
./build/examples/learn_01_first_run --fast
```

入口调用 `init()` 和 `spin()`。加 `--fast` 会减少拍数，保留该课或该项目的关键现象。完整构建后用 `ctest --test-dir build -L tutorial --output-on-failure` 验证。

## 项目教程

源码在 [learn](learn/)，页面在 [docs/api/learn](../docs/api/learn/index.html)。

## 系统示例

| 项目 | 源码 | 领域 | 验收关键词 |
|---|---|---|---|
| [01 步兵自瞄](../docs/api/learn/projects/01-infantry.html) | [01_infantry_aim](projects/01_infantry_aim/) | 单兵视觉打击 | `correction=10` |
| [02 能量机关](../docs/api/learn/projects/02-energy.html) | [02_energy_rune](projects/02_energy_rune/) | 旋转激活机关 | `hits=` |
| [03 雷达站](../docs/api/learn/projects/03-radar.html) | [03_radar_station](projects/03_radar_station/) | 全场多目标感知 | `paired=` |
| [04 云台底盘](../docs/api/learn/projects/04-gimbal.html) | [04_gimbal_chassis](projects/04_gimbal_chassis/) | 运动控制 | `gimbal=` |
| [05 裁判地面站](../docs/api/learn/projects/05-referee.html) | [05_referee_station](projects/05_referee_station/) | 比赛编排与运维 | `phase=` |

项目 01 与 05 需要 YAML。无 YAML 时仍构建 02、03、04。
