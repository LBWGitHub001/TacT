# TACT

[文档首页](docs/api/index.html) · [项目教程 2.0](docs/api/learn/index.html) · [系统设计手册](docs/Guideline.md) · [API 参考](docs/api/index.html#api) · [组件与装配](docs/api/components.html)

**Topics Are Compile-time Types.**

RoboMaster 机载视觉用的单进程计算框架。头文件库，C++20。版本 **2.1.0**。热路径按编译期类型访问，不按 Topic 名字查找。命名空间 `tact`。端口写法是 `tact::InPort<T, "Name">` / `tact::OutPort<T, "Name">` / `tact::StrictOutPort<T, "Name">`，触发写法是 `tact::Listen<"Name">`。

公理与定义见 [docs/Axioms.md](docs/Axioms.md)。装配单位都是组件：`Application` → `Module` | `Device` | `Router` | `Initial`；**Process 只挂 Module，与 Module 不平级。** 数据走三条路：

| 路 | 用户写的类型 | 用途 |
|----|----------------|------|
| 直连 | `InPort` / `OutPort` / `StrictOutPort` | Module 之间单播传当前帧。`InPort` 与 `StrictOutPort` 必须配对；普通 `OutPort` 允许无订阅（启动报 `TACT-W1011`），可用 `has_subscriber<"Name">()` 跳过无订阅计算 |
| 跨 Module 存储 | `GlobalBus<Type, Topic> *` | 坐标系、底盘等。带时间戳，`at(t)` 精确匹配 |
| 模块内存储 | `LocalBus<Type, Topic> *` | 状态机等。只保留当前值 |

新成员请从 [项目教程 2.0](docs/api/learn/index.html) 开始。教程入口只有 learn；五个系统示例在 `examples/projects/`。本地直接打开 `docs/api/learn/index.html` 可离线阅读。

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
./build/examples/learn_01_first_run
xdg-open build/struct/learn_01_first_run.png
```

示例每秒打印一次，从 `ticks=1` 增至 `ticks=10`，约 10 秒后以 0 退出。编译示例时把结构图写到 `build/struct/`（Port 实线，GlobalBus 绑定用虚线，初始化写入用橙色箭头；本机有 Graphviz 则同时写出 PNG 和 PDF，否则只写 DOT）。CMake configure 不导出图片。关掉：`-DTACT_VIEW_STRUCT=OFF`。

可选开关：

| 选项 | 默认 | 作用 |
|------|------|------|
| `TACT_BUILD_EXAMPLES` | ON | 教程与系统示例程序 |
| `TACT_BUILD_TESTS` | ON | GoogleTest 与契约编译失败用例 |
| `TACT_VIEW_STRUCT` | ON | 编译时写出 `build/struct/*.png` 与 `*.pdf` |
| `TACT_WITH_YAML` | ON | 预设 `Parameter`，需要 yaml-cpp（`tact::yaml`） |
| `TACT_WITH_TF` | OFF | 编译期坐标系管理系统，需要 Eigen3（`tact::tf`，见 [docs/TF.md](docs/TF.md)） |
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
examples/learn/          12 节主课、快照与实验
examples/projects/       五个跨领域系统示例
tests/                   单元、集成、编译失败测试及私有夹具
```

## 声明系统

[第 05 课](docs/api/learn/05-assembly.html)用 `tact::Application<Camera, Fusion, Imu>` 声明完整装配。Application 从首个组件推导共同宿主，自动构造所有直接组件并传入宿主引用。每种类型只能列一次。框架在编译期解析 Depends 和端口。先满足显式依赖，再优先构造上游，条件相同时按声明顺序选择。初始化沿用构造顺序，销毁顺序相反。嵌套的 Process 由所属 Module 持有。用 getComponent 按类型访问同一应用中的实例。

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

遇到编号时可运行 `python3 tact/tools/doctor.py explain TACT-E6001`。详见[诊断指南](docs/api/Diagnostics.html)。[第 11 课](docs/api/learn/11-timeout.html)对比连续执行超时与可靠交付等待。

## 项目教程

[项目教程 2.0](docs/api/learn/index.html) 是唯一教程入口：12 节主课、选修实验、阶段快照，以及五个系统示例。建议先运行 [第一次运行](docs/api/learn/01-first-run.html)，再学习 [两个模块如何连线](docs/api/learn/02-wiring.html)。有经验的用户可直接查看 [系统示例](docs/api/learn/projects/01-infantry.html)。模拟采集无需相机、串口或 GPU。

只学入门课时，在仓库根目录执行以下命令。关闭测试和 YAML 后无需下载 GoogleTest 或 yaml-cpp。

```bash
cmake -S . -B build-intro -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF
cmake --build build-intro --target learn_02_wiring
./build-intro/examples/learn_02_wiring --fast
```

首轮输出包含 `sample=7`。`main.cpp` 调用 `init()` 和 `spin()`。开启测试并完整构建后，可以执行 `ctest --test-dir build -L tutorial --output-on-failure`。第 02、05 课的错误程序只在独立的诊断测试中编译。

## 参数配置

[实验 B](docs/api/learn/labs/b-params.html) 与 [裁判地面站](docs/api/learn/projects/05-referee.html) 演示 YAML 与运行期更新，需要 `TACT_WITH_YAML=ON`。业务工程调用 `Parameter::set`，框架不绑定调试宿主。
