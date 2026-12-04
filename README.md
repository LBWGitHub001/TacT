# auto_aim_frame

RoboMaster 机载视觉用的单进程计算框架。头文件库，C++17。热路径按编译期类型访问，不按 Topic 名字查找。

装配单位都是组件：`Application` → `Module` → `Stage`。数据走三条路：

| 路 | 用户写的类型 | 用途 |
|----|----------------|------|
| 直连 | `InPort` / `OutPort` | Module 之间 1-1 传当前帧。同一 Topic 恰好一对，无记忆 |
| 跨 Module 存储 | `GlobalBus<Type, Topic> &` | 坐标系、底盘等。带时间戳，`at(t)` 精确匹配 |
| 模块内存储 | `LocalBus<Type, Topic> &` | 状态机等。只保留当前值 |

何时调用一拍 `run` 由 Trigger 决定：自触发、输入触发（恰好一个 InPort）、接续、信号触发。装配根用 `spin_once()` 跑一拍整棵树，用 `spin()` 按 Module 开线程直到 `request_stop()`。`struct_info()` 打印可读树，`struct_symbol()` 打印 mangled 名，`struct_for_view()` 打印给可视化用的 JSON（能力、Port、Bus、Memory，链顶 `links`）。`info()` 已弃用。把 JSON 交给 [`tools/view_struct.py`](tools/view_struct.py) 可出 Graphviz 图。

设计约束见 [docs/Architecture.md](docs/Architecture.md)、[docs/Dataflow.md](docs/Dataflow.md)、[docs/Trigger.md](docs/Trigger.md)、[docs/Encapsulation.md](docs/Encapsulation.md)。

## 依赖

- CMake 3.16 或更高
- C++17 编译器
- 线程库
- 配置时能访问 GitHub（FetchContent 拉取 GoogleTest 1.14.0，只给测试用）

## 构建与测试

本仓库是独立 CMake 工程 `auto_aim_frame`，不是给别的工程 `add_subdirectory` 的子模块。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/examples/min_app/min_app
xdg-open build/struct/min_app.svg
```

示例打印 `frame=0 recorded=0 detections=2`，并以 0 退出。默认构建会把各示例的结构图写到 `build/struct/`（Port 实线，Bus 虚线；本机有 Graphviz 则是 SVG，否则 DOT）。关掉：`-DAUTO_AIM_VIEW_STRUCT=OFF`。

手动画图或跑脚本测试：

```bash
python3 tools/view_struct.py build/struct/port_line.json --format svg -o /tmp/port_line.svg
python3 tools/test_view_struct.py
```

可选开关：

| 选项 | 默认 | 作用 |
|------|------|------|
| `AUTO_AIM_BUILD_EXAMPLES` | ON | 最小应用 `min_app` |
| `AUTO_AIM_BUILD_TESTS` | ON | GoogleTest 与契约编译失败用例 |
| `AUTO_AIM_VIEW_STRUCT` | ON | 构建时写出 `build/struct/*.svg` |

契约用例在 `ctest` 里跑，不在配置阶段 `try_compile`。CLion 打开本目录即可。

## 目录

```
framework/    组件、端口、存储、触发
examples/min_app/   相机 → 检测 / 录制 → 瞄准
examples/port_line/ 计时源 → 低通 → 卷积打印（纯 Port）
examples/fanout_app/ Tracker 同一份目标扇出：规划 / 目标信息 / debug 三路
examples/continue_app/ 检测线程同线程接续解算和瞄准（ContinuationTrigger）
tests/unit/         端口、存储、插件、触发、spin
tests/integration/  最小应用，含线程版 TaskLoop
tests/compile_fail/ 违反契约时必须编译失败
docs/               设计约束
tools/              struct_for_view → Graphviz
```

## 最小应用

`examples/min_app` 把一条管线装进 `Application`。用户 Module 钉死 Parent 为该 App，声明在 `.hpp`、`run` / 构造在 `.cpp`：

- `CameraModule`：自触发，同一帧分别 `send` 到 `CamToDet` 和 `CamToRec`
- `DetectorModule`：输入触发。`GlobalBus` 取云台角，`LocalBus` 推进状态机，算法不绑存储
- `RecorderModule`：输入触发，收录制路
- `AimModule`：输入触发，收检测结果

同一 Port Topic 必须恰好一个 `OutPort` 和一个 `InPort`。派生 App 里写 `static_assert(check_application<模块...>())`，否则编译失败。运行时端口登记到**该 Application** 的 PortBank，两个 App 实例互不抢 Topic。两路下游是两个 Topic、两次 `send`。

`main` 里 `app.spin_once()` 按构造顺序跑 camera → detector / recorder → aim，不必手写四个 `run()`。

`examples/port_line` 是无 Memory 的纯 Port 链：`Timer` 源发正弦样点 → 低通 → 卷积核 FIR，打印到屏幕。mixin 调用必须写 `this->Trigger::period()` / `this->Port::send`。`main` 里 `app.spin()`，超时后 `request_stop()`。

`examples/fanout_app` 以 `auto_aim_/src/sentry_debug.cpp` 为原型，演示一对多：`TrackerModule` 声明三个 `OutPort`（`TrackToPlan` / `TrackToInfo` / `TrackToDebug`，`Type` 同为 `TargetFrame`），`run()` 里显式 `send` 三次。三路消费者触发方式不同：`PlannerModule` 是 `Timer` 周期轮询最新目标，`InfoPublisherModule` 与 `DebugPlotModule` 是输入触发，后者可配置每帧耗时。槽只留最新一份，慢分支来不及处理的帧被覆盖，不会拖累主链。

`examples/continue_app` 演示 `ContinuationTrigger`：`Camera → Detector → Solver → Aimer → Uart` 中，`SolverModule` 与 `AimerModule` 是接续触发，没有自己的线程，也不会被 `Application::spin()` 拉起。示例里的 `ChainLoop` 在检测线程上 `detector.wait()` 之后依次调用 `detector.run()`、`solver.run()`、`aimer.run()`，所以本帧指令在线程回到 `wait` 前就已写入串口槽，不会错位到下一帧。`Solver` 还用帧时间戳从 `GlobalBus` 里取同一时刻的云台姿态。
