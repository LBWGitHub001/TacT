# TACT

[文档首页](docs/api/index.html) · [37 节教程](docs/api/Tutorials.html) · [系统设计手册](docs/Guideline.md) · [API 参考](docs/api/index.html#api) · [组件与装配](docs/api/components.html)

**Topics Are Compile-time Types.**

RoboMaster 机载视觉用的单进程计算框架。头文件库，C++20。版本 **2.0.0**。热路径按编译期类型访问，不按 Topic 名字查找。命名空间 `tact`。端口写法是 `tact::InPort<T, "Name">`，触发写法是 `tact::Listen<"Name">`。

公理与定义见 [docs/Axioms.md](docs/Axioms.md)。装配单位都是组件：`Application` → `Module` | `Device` | `Router` | `Initial`；**Process 只挂 Module，与 Module 不平级。** 数据走三条路：

| 路 | 用户写的类型 | 用途 |
|----|----------------|------|
| 直连 | `InPort` / `OutPort` | Module 之间 1-1 传当前帧。同一 Topic 恰好一对，无记忆 |
| 跨 Module 存储 | `GlobalBus<Type, Topic> *` | 坐标系、底盘等。带时间戳，`at(t)` 精确匹配 |
| 模块内存储 | `LocalBus<Type, Topic> *` | 状态机等。只保留当前值 |

从 [第 01 课](docs/api/Tutorial01.html) 开始，先跑通一帧，再按需选择 [数据通信](docs/Dataflow.md)、[触发机制](docs/Trigger.md) 和 [线程管理](docs/Thread.md)。本地直接打开 `docs/api/index.html` 可离线浏览和搜索全部文档。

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
./build/examples/lesson_01_hello
xdg-open build/struct/lesson_01_hello.png
```

示例每秒打印一次，从 `ticks=1` 增至 `ticks=10`，约 10 秒后以 0 退出。编译示例时把结构图写到 `build/struct/`（Port 实线，GlobalBus 绑定用虚线，初始化写入用橙色箭头；本机有 Graphviz 则同时写出 PNG 和 PDF，否则只写 DOT）。CMake configure 不导出图片。关掉：`-DTACT_VIEW_STRUCT=OFF`。

可选开关：

| 选项 | 默认 | 作用 |
|------|------|------|
| `TACT_BUILD_EXAMPLES` | ON | 分级教程程序 |
| `TACT_BUILD_TESTS` | ON | GoogleTest 与契约编译失败用例 |
| `TACT_VIEW_STRUCT` | ON | 编译时写出 `build/struct/*.png` 与 `*.pdf` |
| `TACT_WITH_YAML` | ON | 预设 `Parameter`，需要 yaml-cpp（`tact::yaml`） |
| `TACT_DIAGNOSTICS` | DEBUG | OFF、DEBUG、STRICT 控制可选告警，必要契约检查始终开启 |
| `TACT_RUNTIME_STATS` | OFF | 记录普通端口的发布、不同版本消费和跳过量 |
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
tact/component/   Application / Module / Process、Initial、Parameter、Server、DataFanout / DataSelector、Device
tact/port/        InPort / OutPort、RequestPort / ResponsePort
tact/memory/      GlobalMemory / LocalMemory
tact/trigger/     Timer、InputTrigger、TaskLoop
examples/beginner/       01–06  第一拍、端口和触发
examples/intermediate/   07–13  过程、状态与参数
examples/advanced/       14–22  路由、服务、设备与扩展
examples/systems/        23–28  相机、跟踪、模式切换和自瞄回放
examples/debugging/      29–37  编译诊断、数据丢失、停机与隔离
tests/                   单元、集成、编译失败测试及私有夹具
```

## 声明系统

[第 24 课](docs/api/Tutorial24.html)用 `tact::Application<Camera, Fusion, Imu>` 声明完整装配。Application 从首个组件推导共同宿主，自动构造所有直接组件并传入宿主引用。每种类型只能列一次。框架在编译期解析 Depends 和端口。先满足显式依赖，再优先构造上游，条件相同时按声明顺序选择。初始化沿用构造顺序，销毁顺序相反。嵌套的 Process 由所属 Module 持有。用 getComponent 按类型访问同一应用中的实例。

```cpp
using App = tact::Application<Camera, Fusion, Imu>;

int main()
{
  App app;
  auto & fusion = app.getComponent<Fusion>();
  fusion.limit = 10;
  app.init();
  app.spin();
}
```

组件内部用 `tact::Depends<Camera>` 声明依赖，在 `init()` 或 `run()` 中通过 `getComponent<Camera>()` 访问。更多用法见[自动装配与依赖](docs/api/components.html#system)。

## 诊断

遇到编号时可运行 `python3 tact/tools/doctor.py explain TACT-E6001`。详见[诊断指南](docs/api/Diagnostics.html)。[第 36 课](docs/api/Tutorial36.html)对比连续执行超时，[第 37 课](docs/api/Tutorial37.html)追踪可靠交付等待。

## 分级教程

[教程目录](docs/api/Tutorials.html) 提供 37 节中文教程。建议先运行 [第一拍](docs/api/Tutorial01.html)，再学习 [端口配对](docs/api/Tutorial02.html)。有经验的用户可直接查看 [模式切换](docs/api/Tutorial26.html) 或 [自瞄回放](docs/api/Tutorial28.html)。模拟采集无需相机、串口或 GPU。

只学入门课时，在仓库根目录执行以下命令。关闭测试和 YAML 后无需下载 GoogleTest 或 yaml-cpp。

```bash
cmake -S . -B build-intro -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF
cmake --build build-intro --target lesson_02_ports
./build-intro/examples/lesson_02_ports
```

首轮输出包含 `sample=7`。`main.cpp` 调用 `init()` 和 `spin()`。`application.hpp` 中的定时源每秒发一个样本，接收模块由 `InputTrigger` 唤醒，收到第 10 个样本后请求停机。开启测试并完整构建后，可以执行 `ctest --test-dir build -L tutorial --output-on-failure`。第 29、30 课的错误程序只在独立的诊断测试中编译。

## 参数配置

[第 12 课](docs/api/Tutorial12.html) 演示内嵌 YAML，[第 13 课](docs/api/Tutorial13.html) 演示多个模块读取同一参数表。[第 22 课](docs/api/Tutorial22.html) 演示运行期更新。三课都需要 `TACT_WITH_YAML=ON`。业务工程调用 `Parameter::set`，框架不绑定调试宿主。
