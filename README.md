# TACT

[文档首页](docs/api/index.html) · [系统设计手册](docs/Guideline.md) · [API 参考](docs/api/index.html#api) · [组件与装配](docs/api/components.html)

**Topics Are Compile-time Types.**

RoboMaster 机载视觉用的单进程计算框架。头文件库，C++20。热路径按编译期类型访问，不按 Topic 名字查找。命名空间 `tact`。Topic 规范写法是 `tact::Topic<"Name">`：字符串字面量做成编译期类型，同一条线两端写同一个名字。

公理与定义见 [docs/Axioms.md](docs/Axioms.md)。装配单位都是组件：`Application` → `Module` | `Device` | `Router` | `Initial`；**Process 只挂 Module，与 Module 不平级。** 数据走三条路：

| 路 | 用户写的类型 | 用途 |
|----|----------------|------|
| 直连 | `InPort` / `OutPort` | Module 之间 1-1 传当前帧。同一 Topic 恰好一对，无记忆 |
| 跨 Module 存储 | `GlobalBus<Type, Topic> *` | 坐标系、底盘等。带时间戳，`at(t)` 精确匹配 |
| 模块内存储 | `LocalBus<Type, Topic> *` | 状态机等。只保留当前值 |

从 [最小应用](docs/Encapsulation.md) 开始，先跑通一帧，再按需选择 [数据通信](docs/Dataflow.md)、[触发机制](docs/Trigger.md) 和 [线程管理](docs/Thread.md)。本地直接打开 `docs/api/index.html` 可离线浏览和搜索全部文档。

设计约束见 [docs/Axioms.md](docs/Axioms.md)、[docs/Layers.md](docs/Layers.md)、[docs/Architecture.md](docs/Architecture.md)、[docs/Dataflow.md](docs/Dataflow.md)、[docs/Trigger.md](docs/Trigger.md)、[docs/Encapsulation.md](docs/Encapsulation.md)、[docs/Thread.md](docs/Thread.md)。使用 TacT 的业务工程按 [docs/ProjectLayers.md](docs/ProjectLayers.md) 分成 Methods / Modules / Application。

## 依赖

- CMake 3.16 或更高
- C++20 编译器
- 线程库
- 配置时能访问 GitHub（FetchContent 拉取 GoogleTest 1.14.0，只给测试用）
- 可选：yaml-cpp（`TACT_WITH_YAML`，系统没有则 FetchContent 0.8.0）

## 构建与测试

本仓库是独立 CMake 工程 `tact`，不是给别的工程 `add_subdirectory` 的子模块。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/examples/min_app/min_app
xdg-open build/struct/min_app.png
```

示例打印 `frame=0 recorded=0 detections=2`，并以 0 退出。编译示例时把结构图写到 `build/struct/`（Port 实线，Bus 虚线；本机有 Graphviz 则同时写出 PNG 和 PDF，否则只写 DOT）。CMake configure 不导出图片。关掉：`-DTACT_VIEW_STRUCT=OFF`。

可选开关：

| 选项 | 默认 | 作用 |
|------|------|------|
| `TACT_BUILD_EXAMPLES` | ON | 最小应用 `min_app` |
| `TACT_BUILD_TESTS` | ON | GoogleTest 与契约编译失败用例 |
| `TACT_VIEW_STRUCT` | ON | 编译时写出 `build/struct/*.png` 与 `*.pdf` |
| `TACT_WITH_YAML` | ON | 预设 `Parameter`，需要 yaml-cpp（`tact::yaml`） |
| `TACT_SANITIZER` | 空 | GCC / Clang 可选 `address`（ASan）或 `thread`（TSan） |

用独立构建目录运行并发压力测试。启用消毒器后，CTest 按测试程序分组，普通构建仍逐用例登记。

```bash
for san in address thread; do
  cmake -S . -B "build-$san" -DTACT_SANITIZER="$san" -DTACT_VIEW_STRUCT=OFF
  cmake --build "build-$san" --target concurrency_test -j4
  ctest --test-dir "build-$san" -R '^concurrency_test$' --output-on-failure
done
```

契约用例在 `ctest` 里跑，不在配置阶段 `try_compile`。CLion 打开本目录即可。

## 目录

```
tact/tact.hpp     用户总头：一次收齐组件、存储、触发器、端口
tact/core/        概念：IPort、Bus、Plugin、类型检查
tact/component/   Application / Module / Process / Algorithm、Initial、Parameter、Server、DataFanout / DataSelector、Device
tact/port/        InPort / OutPort、RequestPort / ResponsePort
tact/memory/      GlobalMemory / LocalMemory
tact/trigger/     Timer、InputTrigger、TaskLoop
examples/<app>/main.cpp          入口
examples/<app>/application.hpp   装配根，只组合 module/
examples/<app>/module/           Module / Process / Device 与载荷类型
examples/min_app/                相机 → 检测 / 录制 → 瞄准
examples/port_line/              计时源 → 低通 → 卷积打印（纯 Port）
examples/fanout_app/             Tracker 同一份目标扇出：规划 / 目标信息 / debug 三路
examples/continue_app/           Detector 内 Solver / Aimer 两个 Process，同线程 detect → solve → aim
examples/param_app/              Parameter 把 YAML 装进一张表，调用端只拿 ReadOnly
examples/router_app/             DataFanout / DataSelector，控制线运行期切 mask / index
examples/device_app/             Device 自持线程相机 → InputTrigger Sink
tests/unit/         端口、存储、插件、触发、spin
tests/integration/  最小应用，含线程版 TaskLoop
tests/compile_fail/ 违反契约时必须编译失败
docs/               设计约束；工程分层见 docs/ProjectLayers.md
tact/tools/         struct_for_view → Graphviz
```

## 最小应用

`examples/min_app` 把一条管线装进 `Application`。用户 Module 钉死 Parent 为该 App，声明在 `.hpp`、`run` / 构造在 `.cpp`：

- `CameraModule`：自触发，同一帧分别 `send` 到 `Topic<"RawImage">` 和 `Topic<"RecordImage">`
- `DetectorModule`：输入触发。`GlobalBus` 取云台角，`LocalBus` 推进状态机，算法不绑存储
- `RecorderModule`：输入触发，收录制路
- `AimModule`：输入触发，收检测结果

同一 Port Topic 必须恰好一个 `OutPort` 和一个 `InPort`。派生 App 里写 `static_assert(check_application<模块...>())`，否则编译失败。运行时端口登记到**该 Application** 的 PortBank，两个 App 实例互不抢 Topic。两路下游是两个 Topic、两次 `send`。

`main` 里先 `app.init()`，再 `app.spin_once()` 按构造顺序跑 camera → detector / recorder → aim，不必手写四个 `run()`。

`examples/port_line` 是无 Memory 的纯 Port 链：`Timer` 源发正弦样点 → 低通 → 卷积核 FIR，打印到屏幕。mixin 调用必须写 `this->Trigger::period()` / `this->Port::send`。`main` 里 `app.spin()`，超时后 `request_stop()`。

`examples/fanout_app` 以 `auto_aim_/src/sentry_debug.cpp` 为原型，演示一对多：`TrackerModule` 声明三个 `OutPort`（`TrackedTarget` / `TelemetryTarget` / `DebugTarget`，`Type` 同为 `TargetFrame`），`run()` 里显式 `send` 三次。三路消费者触发方式不同：`PlannerModule` 是 `Timer` 周期轮询最新目标，`InfoPublisherModule` 与 `DebugPlotModule` 是输入触发，后者可配置每帧耗时。槽只留最新一份，慢分支来不及处理的帧被覆盖，不会拖累主链。

`examples/router_app` 用现成 `DataFanout` / `DataSelector`（`layer::Router`，不占线程）：控制 Module 每拍 `send` mask / index，`spin_once` 里切出口和入口。合并 / 分发是 Router 内部 `get` 再 `send`，不是一条 Wire 接到多个 In。

`examples/device_app` 用 `Device`：相机自持 `std::thread` 里 `send`，框架不给它开线程。下游 Sink 是 `InputTrigger` Module，`app.spin()` 只拉起 Sink。`request_stop` 时 Device 自己 join 内部线程。

## 参数配置

开启 YAML 支持后，把参数组件放在消费者之前。参数表按点号分隔的键组织。需要运行时调参的模块应在每拍开始时读取快照。详见 [参数与在线更新](docs/api/parameters.html)。

`examples/param_app` 是 `Parameter → Source → Filter → Sink`。`Source` 读幅值、频率、偏置，`Filter` 读 `ekf.r_yaw`，`Sink` 读半径、编号和 `retry`。默认构造走内嵌 YAML；`./param_app examples/param_app/configs/standard.yaml` 从文件载入。

`examples/continue_app` 演示 Process 只挂 Module：`Camera → Detector → Uart`。`SolverProcess` 与 `AimerProcess` 是 `DetectorModule` 的成员，没有 Port、没有 Trigger、没有框架线程。`detector.run()` 里 `detect → solver → aimer` 再 `send`，中间数据是函数参数，本帧指令在检测线程回到 `wait` 前就已写入串口槽。`Solver` 还用帧时间戳从 `GlobalBus` 里取同一时刻的云台姿态。`app.spin()` 只给三个 Module 开线程。

## OmniScope 在线调参

`Parameter` 从 YAML 发布参数表，运行期消费 OmniScope 的 JSON 改值并写回同一条总线。业务模块在每拍读取一次参数快照。在线更新在内存中生效，进程重启后重新读取 YAML。

```bash
git clone --depth 1 git@github.com:nuaa-rm/OmniScope.git third_party/OmniScope
cmake -S . -B build -DTACT_WITH_OMNISCOPE=ON -DTACT_VIEW_STRUCT=OFF
cmake --build build --target omniscope_params -j4
ctest --test-dir build -R 'omniscope_params_e2e' --output-on-failure
```

`third_party/OmniScope/` 是本地独立仓库，TacT 会忽略这个目录。构建需要 OmniScope C++ SDK 的依赖及 Python 3（启用测试时）。业务程序链接 `tact::omniscope`，可参考示例的装配顺序。

### 用 Watch 验证热调参

在 TacT 根目录构建上述示例后，打开两个终端。先在第一个终端启动示例，并保持其标准输入打开。

```bash
printf 'gain: 1\n' > build/omniscope-demo.yaml
./build/omniscope_params build/omniscope-demo.yaml 15000
```

在第二个终端启动包含热调参面板的 OmniScope 本地副本。若改过前端源码，先运行 `./host/ui/build.sh`。

```bash
cd third_party/OmniScope
./host/start.sh
```

在门户里打开 `tact-param-demo` 的 Watch，按键名 `gain` 提交新值。在线设备需要由此 Host 注册为队首。第一个终端打印 `applied=...` 时表示业务模块已读到该值。验证完成后，在第一个终端按回车即可结束示例。

远端 OmniScope 克隆命令只提供 SDK 和 Host 原始源码。Watch 热调参面板位于本次修改的本地 OmniScope 副本，重新克隆时需另行保留这些改动。CLI 联调测试只依赖原始 SDK 和 Host 控制通道。
