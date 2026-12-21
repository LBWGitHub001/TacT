# TacT 分级教程

[中文教程与结构图](../docs/api/Tutorials.html) · [构建说明](../README.md) · [系统设计手册](../docs/Guideline.md)

在仓库根目录配置后，按需构建一课。前 11 课无需外部 SDK。

```bash
cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON
cmake --build build --target lesson_01_hello
./build/examples/lesson_01_hello
```

各课默认运行约 10 秒。入口调用 `init()` 和 `spin()`，框架为各 Module 启动线程。`Timer` 驱动周期任务，`Listen` 在输入更新时唤醒下游。模块调用 `request_stop()` 后，框架回收线程。加 `--fast` 会减少拍数，保留触发周期。下表列出输出片段，多线程输出的先后次序可能不同。

第 01 课展示自动构造，第 24 课展示 `Depends<Camera>`，第 35 课展示派生 App。调用 `app.getComponent<T>()` 可取得当前应用的组件引用。

普通课程在 `application.hpp` 中通过 `tact::Application<...>` 声明全部直接组件，`main.cpp` 演示调度并校验结果。第 12、13、22 课需要 YAML。第 29、30 课的 `broken.cpp` 故意编译失败，默认构建不会包含它们。完整构建后用 `ctest --test-dir build -L tutorial --output-on-failure` 验证。

## 基础入门

| 教程 | 源码 | 验收输出或关键词 |
|---|---|---|
| [01  运行第一拍](../docs/api/Tutorial01.html) | [01_hello](beginner/01_hello/) | `ticks=1` |
| [02  发布与接收](../docs/api/Tutorial02.html) | [02_ports](beginner/02_ports/) | `sample=7` |
| [03  周期触发](../docs/api/Tutorial03.html) | [03_timer](beginner/03_timer/) | `ticks=10` |
| [04  按输入唤醒](../docs/api/Tutorial04.html) | [04_input_trigger](beginner/04_input_trigger/) | `received=7` |
| [05  串联三级管线](../docs/api/Tutorial05.html) | [05_pipeline](beginner/05_pipeline/) | `calibrated=5` |
| [06  导出系统结构](../docs/api/Tutorial06.html) | [06_structure](beginner/06_structure/) | `RawSample` |

## 过程与状态

| 教程 | 源码 | 验收输出或关键词 |
|---|---|---|
| [07  拆分同步过程](../docs/api/Tutorial07.html) | [07_process](intermediate/07_process/) | `offset=7` |
| [08  共享模块内状态](../docs/api/Tutorial08.html) | [08_local_bus](intermediate/08_local_bus/) | `count=2` |
| [09  跨模块共享姿态](../docs/api/Tutorial09.html) | [09_global_bus](intermediate/09_global_bus/) | `yaw=15` |
| [10  写入初值](../docs/api/Tutorial10.html) | [10_initial](intermediate/10_initial/) | `initial=8` |
| [11  按时间戳查历史](../docs/api/Tutorial11.html) | [11_timestamp](intermediate/11_timestamp/) | `historical=12` |
| [12  读取 YAML 参数](../docs/api/Tutorial12.html) | [12_parameter](intermediate/12_parameter/) | `gain=3` |
| [13  共享分组配置](../docs/api/Tutorial13.html) | [13_configuration](intermediate/13_configuration/) | `exposure=8 threshold=4` |

## 通信与调度

| 教程 | 源码 | 验收输出或关键词 |
|---|---|---|
| [14  显式多路输出](../docs/api/Tutorial14.html) | [14_outputs](advanced/14_outputs/) | `preview=42` |
| [15  按掩码分发](../docs/api/Tutorial15.html) | [15_fanout](advanced/15_fanout/) | `record=2` |
| [16  动态选择输入](../docs/api/Tutorial16.html) | [16_selector](advanced/16_selector/) | `main=10 backup=20` |
| [17  请求与回复](../docs/api/Tutorial17.html) | [17_service](advanced/17_service/) | `applied=80` |
| [18  接入设备回调](../docs/api/Tutorial18.html) | [18_device](advanced/18_device/) | `frame=42` |
| [19  无载荷唤醒](../docs/api/Tutorial19.html) | [19_signal](advanced/19_signal/) | `resets=1` |
| [20  自定义触发条件](../docs/api/Tutorial20.html) | [20_custom_trigger](advanced/20_custom_trigger/) | `captures=1` |
| [21  组合自定义插件](../docs/api/Tutorial21.html) | [21_plugin](advanced/21_plugin/) | `boots=1` |
| [22  运行期调参](../docs/api/Tutorial22.html) | [22_live_parameters](advanced/22_live_parameters/) | `before=3 after=7` |

## 系统设计

| 教程 | 源码 | 验收输出或关键词 |
|---|---|---|
| [23  采集、预览与录像](../docs/api/Tutorial23.html) | [23_camera](systems/23_camera/) | `record=41` |
| [24  同步图像与姿态](../docs/api/Tutorial24.html) | [24_fusion](systems/24_fusion/) | `yaw=12 misses=1` |
| [25  检测与连续跟踪](../docs/api/Tutorial25.html) | [25_tracking](systems/25_tracking/) | `locked=1 after_loss=0` |
| [26  切换自瞄与能量机关](../docs/api/Tutorial26.html) | [26_mode_switch](systems/26_mode_switch/) | `aim=10 buff=200` |
| [27  并行双相机](../docs/api/Tutorial27.html) | [27_stereo](systems/27_stereo/) | `paired=42` |
| [28  装配完整自瞄回放](../docs/api/Tutorial28.html) | [28_auto_aim](systems/28_auto_aim/) | `correction=10 valid=1 invalid=2` |

## 排错与测试

| 教程 | 源码 | 验收输出或关键词 |
|---|---|---|
| [29  排查载荷类型不一致](../docs/api/Tutorial29.html) | [29_payload](debugging/29_payload/) | `sample=7` |
| [30  排查重复输出](../docs/api/Tutorial30.html) | [30_duplicate](debugging/30_duplicate/) | `backup=2` |
| [31  复现覆盖和跳帧](../docs/api/Tutorial31.html) | [31_slow_consumer](debugging/31_slow_consumer/) | `skipped=` |
| [32  处理数据尚未到达](../docs/api/Tutorial32.html) | [32_missing](debugging/32_missing/) | `missing=1 recovered=15` |
| [33  诊断未初始化调用](../docs/api/Tutorial33.html) | [33_init_order](debugging/33_init_order/) | `rejected=1` |
| [34  唤醒等待线程并退出](../docs/api/Tutorial34.html) | [34_shutdown](debugging/34_shutdown/) | `idle_calls=0` |
| [35  验证应用实例隔离](../docs/api/Tutorial35.html) | [35_isolation](debugging/35_isolation/) | `first=` |
| [36 定位连续执行超时](../docs/api/Tutorial36.html) | [36_run_budget](debugging/36_run_budget/) | `processed=4` |
| [37 查找可靠交付的等待点](../docs/api/Tutorial37.html) | [37_delivery](debugging/37_delivery/) | `confirmed=4` |
