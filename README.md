# TACT

**Topics Are Compile-time Types.**

RoboMaster 机载视觉用的单进程计算框架。头文件库，C++17。热路径按编译期类型访问，不按 Topic 名字查找。命名空间 `tact`。

公理与定义见 [docs/Axioms.md](docs/Axioms.md)。装配单位都是组件：`Application` → `Module` | `Device` | `Router` | `Initial`；**Process 只挂 Module，与 Module 不平级。** 数据走三条路：

| 路 | 用户写的类型 | 用途 |
|----|----------------|------|
| 直连 | `InPort` / `OutPort` | Module 之间 1-1 传当前帧。同一 Topic 恰好一对，无记忆 |
| 跨 Module 存储 | `GlobalBus<Type, Topic> *` | 坐标系、底盘等。带时间戳，`at(t)` 精确匹配 |
| 模块内存储 | `LocalBus<Type, Topic> *` | 状态机等。只保留当前值 |

生命周期：构造（登记 + `install_ports`）→ `app.init()` 串行走整树 → 才允许 `run` / `spin` / `spin_once`。Create*Bus 写在用户 `init()`。何时调用一拍 `run` 由 Trigger 决定：自触发、`InputTrigger<Topic>`（听该 InPort）、信号触发。Trigger 只存在于 Module。框架线程由 `enable_thread` 声明，只有 Module 可以混入。同线程后续计算是 Module 内的 Process，没有 Trigger。Device 自持线程，在 `init()` 里起、框架不创建、不 join。装配根用 `spin_once()` 跑一拍整棵树（Device / Initial / Process 默认空），用 `spin()` 给带 `enable_thread` 的 Module 开线程直到 `request_stop()`。`struct_info()` 打印可读树，`struct_symbol()` 打印 mangled 名，`struct_for_view()` 打印给可视化用的 JSON（能力含 `thread`、Port、Bus、Memory，链顶 `links`）。`info()` 已弃用。把 JSON 交给 [`tact/tools/view_struct.py`](tact/tools/view_struct.py) 可出 Graphviz 图。

设计约束见 [docs/Axioms.md](docs/Axioms.md)、[docs/Layers.md](docs/Layers.md)、[docs/Architecture.md](docs/Architecture.md)、[docs/Dataflow.md](docs/Dataflow.md)、[docs/Trigger.md](docs/Trigger.md)、[docs/Encapsulation.md](docs/Encapsulation.md)、[docs/Thread.md](docs/Thread.md)。

## 依赖

- CMake 3.16 或更高
- C++17 编译器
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

手动画图或跑脚本测试：

```bash
python3 tact/tools/view_struct.py build/struct/port_line.json --format png -o /tmp/port_line.png
python3 tact/tools/test_view_struct.py
```

可选开关：

| 选项 | 默认 | 作用 |
|------|------|------|
| `TACT_BUILD_EXAMPLES` | ON | 最小应用 `min_app` |
| `TACT_BUILD_TESTS` | ON | GoogleTest 与契约编译失败用例 |
| `TACT_VIEW_STRUCT` | ON | 编译时写出 `build/struct/*.png` 与 `*.pdf` |
| `TACT_WITH_YAML` | ON | 预设 `ParaServer`，需要 yaml-cpp（`tact::yaml`） |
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
tact/component/   Application / Module / Process / Algorithm、Initial、Parameter / ParaServer、Server、DataFanout / DataSelector、Device
tact/port/        InPort / OutPort、RequestPort / ResponsePort
tact/memory/      GlobalMemory / LocalMemory
tact/trigger/     Timer、InputTrigger、TaskLoop
examples/min_app/      相机 → 检测 / 录制 → 瞄准
examples/port_line/ 计时源 → 低通 → 卷积打印（纯 Port）
examples/fanout_app/ Tracker 同一份目标扇出：规划 / 目标信息 / debug 三路
examples/continue_app/ Detector 内 Solver / Aimer 两个 Process，同线程 detect → solve → aim
examples/param_app/    ParaServer 把 YAML 装进 GlobalBus，调用端只拿 ReadOnly
examples/router_app/   DataFanout / DataSelector，控制线运行期切 mask / index
examples/device_app/   Device 自持线程相机 → InputTrigger Sink
tests/unit/         端口、存储、插件、触发、spin
tests/integration/  最小应用，含线程版 TaskLoop
tests/compile_fail/ 违反契约时必须编译失败
docs/               设计约束
tact/tools/         struct_for_view → Graphviz
```

依赖只能自上而下：业务 → component / memory / trigger / port → core。component 可以 include `tact/port/`，其余现成实现互不 include。业务也可以直接依赖 core。用户写 `#include "tact/tact.hpp"` 即可。`CreateGlobalBus` 必须见到 `tact/memory/memory.hpp`。`ParaServer` 只在链接 `tact::yaml` 时进入总头。流水线用 `send` / `get`；可靠交付用 `ResponsePort::deliver` / `RequestPort::take`。

## 最小应用

`examples/min_app` 把一条管线装进 `Application`。用户 Module 钉死 Parent 为该 App，声明在 `.hpp`、`run` / 构造在 `.cpp`：

- `CameraModule`：自触发，同一帧分别 `send` 到 `CamToDet` 和 `CamToRec`
- `DetectorModule`：输入触发。`GlobalBus` 取云台角，`LocalBus` 推进状态机，算法不绑存储
- `RecorderModule`：输入触发，收录制路
- `AimModule`：输入触发，收检测结果

同一 Port Topic 必须恰好一个 `OutPort` 和一个 `InPort`。派生 App 里写 `static_assert(check_application<模块...>())`，否则编译失败。运行时端口登记到**该 Application** 的 PortBank，两个 App 实例互不抢 Topic。两路下游是两个 Topic、两次 `send`。

`main` 里先 `app.init()`，再 `app.spin_once()` 按构造顺序跑 camera → detector / recorder → aim，不必手写四个 `run()`。

`examples/port_line` 是无 Memory 的纯 Port 链：`Timer` 源发正弦样点 → 低通 → 卷积核 FIR，打印到屏幕。mixin 调用必须写 `this->Trigger::period()` / `this->Port::send`。`main` 里 `app.spin()`，超时后 `request_stop()`。

`examples/fanout_app` 以 `auto_aim_/src/sentry_debug.cpp` 为原型，演示一对多：`TrackerModule` 声明三个 `OutPort`（`TrackToPlan` / `TrackToInfo` / `TrackToDebug`，`Type` 同为 `TargetFrame`），`run()` 里显式 `send` 三次。三路消费者触发方式不同：`PlannerModule` 是 `Timer` 周期轮询最新目标，`InfoPublisherModule` 与 `DebugPlotModule` 是输入触发，后者可配置每帧耗时。槽只留最新一份，慢分支来不及处理的帧被覆盖，不会拖累主链。

`examples/router_app` 用现成 `DataFanout` / `DataSelector`（`layer::Router`，不占线程）：控制 Module 每拍 `send` mask / index，`spin_once` 里切出口和入口。合并 / 分发是 Router 内部 `get` 再 `send`，不是一条 Wire 接到多个 In。

`examples/device_app` 用 `Device`：相机自持 `std::thread` 里 `send`，框架不给它开线程。下游 Sink 是 `InputTrigger` Module，`app.spin()` 只拉起 Sink。`request_stop` 时 Device 自己 join 内部线程。

## Bus 权限句柄

`GlobalBus<Type, Topic> *` 默认可读可写。需要收窄权限时，用它的三个嵌套句柄类型（`LocalBus` 同样有）：句柄可默认构造，在 `init()` 里赋值。

| 句柄 | 能做什么 | 拷贝 |
|------|----------|------|
| `GlobalBus<T, Topic>::ReadOnly` | `at(t)` | 可拷贝 |
| `GlobalBus<T, Topic>::WriteOnly` | `put(t, ...)` | 只能移动 |
| `GlobalBus<T, Topic>::ReadWrite` | 读写 | 只能移动 |

```cpp
auto & bus = this->GlobalAccess::CreateGlobalBus<Pose, PoseByTime>();
PoseBus::WriteOnly writer(bus);      // 只写
PoseBus::ReadOnly  reader(bus);      // 只读
PoseBus::ReadOnly  down = rw;        // ReadWrite 可降级成 ReadOnly
void consume(PoseBus::ReadOnly r);   // 形参收 ReadOnly，传完整 bus 也行
```

权限只能降不能升：`ReadWrite` → `ReadOnly`，反过来不行；`const GlobalBus &` 只能得到 `ReadOnly`。句柄就是一个指针，没有额外开销。这是编译期类型约束，不是安全边界，拿着完整 bus 引用的人仍可写。`CreateGlobalBus` / `CreateLocalBus` 不变。

## 参数

`tact::Parameter<App>` 是 Initial 的一种：`publish<P, Topic>(value)` 把初值写入 `GlobalBus<P, Topic>`。`tact::ParaServer<App>` 再从 Parameter 派生，读 YAML 后按 key `publish`。其他 Module 只拿只读句柄，热路径读的是 Bus 里那一份，不再查字符串。YAML 用 CMake 目标 `tact::yaml`（`TACT_WITH_YAML=ON`，默认开）。框架本体不依赖 yaml-cpp，关掉后没有 `ParaServer` 和 `param_app`；`Parameter` 仍在。

```cpp
struct Server : tact::ParaServer<App> {
  explicit Server(App & app) : ParaServer(app) {}
  void init() override {
    load_file("configs/standard.yaml");
    publish<SourceParams, SourceCfg>("source");  // init_memory + put
  }
};

struct SourceModule : tact::Module<App, tact::SelfTrigger> {
  using Bus = tact::GlobalBus<SourceParams, SourceCfg>;
  explicit SourceModule(App & app) : Module(app) {}
  void init() override {
    CREATE_GLOBAL_BUS(parameter_);
  }
  Bus::ReadOnly parameter_;   // 热路径 parameter_.value().amplitude
};
```

- `Parameter` / `ParaServer` 是 Initial，建议声明在消费者之前，init 先填后绑。不是 Module，不占线程。`init_memory` 只能在 Initial 上。
- 调用端是 `GlobalBus<P, Topic>::ReadOnly`。`latest()` 没有 put 过返回空，`value()` 返回 `const P &`，尚未 put 抛 `logic_error`。没有 `put`。
- key 缺失或类型不对，`publish` 抛 `std::runtime_error`。`P` 的字段形状由示例侧的 `YAML::convert<P>` 决定。
- 改 YAML 不重编，但要重启进程；改 `P` 的字段要重编用到它的 Module。
- 这是编译期类型约束：拿着完整 `GlobalBus &` 的人仍可写。`ParaServer` 不占线程。

`examples/param_app` 是 `Server → Source → Filter → Sink`。`Source` 读幅值、频率、偏置，`Filter` 读 `r_yaw`，`Sink` 读半径、编号和 `retry`。默认构造走内嵌 YAML；`./param_app examples/param_app/configs/standard.yaml` 从文件载入。

`examples/continue_app` 演示 Process 只挂 Module：`Camera → Detector → Uart`。`SolverProcess` 与 `AimerProcess` 是 `DetectorModule` 的成员，没有 Port、没有 Trigger、没有框架线程。`detector.run()` 里 `detect → solver → aimer` 再 `send`，中间数据是函数参数，本帧指令在检测线程回到 `wait` 前就已写入串口槽。`Solver` 还用帧时间戳从 `GlobalBus` 里取同一时刻的云台姿态。`app.spin()` 只给三个 Module 开线程。
