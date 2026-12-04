# 层级

本文介绍六种层级的特点。什么允许、什么禁止，仍以 [Axioms.md](Axioms.md) 为准。能力包与目录见 [Architecture.md](Architecture.md)。谁开线程见 [Thread.md](Thread.md)。何时 `run` 见 [Trigger.md](Trigger.md)。怎么装配见 [Encapsulation.md](Encapsulation.md)。数据三条路见 [Dataflow.md](Dataflow.md)。

六种层级是**同一类组件**的不同标签，不是六套对象模型。差异只来自打开了哪些能力、以及谁负责反复调用 `run()`。

## 所有层级都一样

每一种层级都是 `IPlugin`，经 `Plugin<Parent, Layer, 能力...>` 打开能力。

- **构造**：把子组件登记到父节点；带 Port 的在构造里 `install_ports`。不在这里 `Create*Bus`，不在这里 `run`。
- **`init()`**：一次性准备。`app.init()` 串行走整树。Create*Bus、`init_memory`、设备 SDK 的启动都写在这里。未走过链顶 `init` 则 `run` / `spin` / `spin_once` 抛错。
- **`run()`**：永远是一拍。不循环、不 `wait`、不 `join`。热路径无虚函数要求；入口仍叫 `run`。
- **`request_stop()`**：置停并递归子组件。框架随后 join 的只是它自己 `spin()` 开出来的线程。
- **诊断**：都进 `struct_info` / `struct_for_view`。JSON 有 `layer`、`capabilities`、Port / Bus / Memory、子节点。未知能力不会凭空出现。
- **`parent()` / `highest()`**：直接上层、链顶 Application。

不是组件的东西：Port、Trigger、Memory、Bus、Wire、Highest。它们不是一层。

```mermaid
flowchart TB
  Highest[Highest 无实例]
  App[Application]
  Mod[Module]
  Dev[Device]
  Rtr[Router]
  Ini[Initial]
  Proc[Process]
  Highest --> App
  App --> Mod
  App --> Dev
  App --> Rtr
  App --> Ini
  Mod --> Proc
```

链条：`Highest` → Application → Module | Device | Router | Initial。**Process 只挂 Module，与 Module 不平级。**

## 对照

| 层级 | 挂在哪 | Port | Bus | Trigger | 框架线程 | 谁反复调 `run` |
|------|--------|------|-----|---------|----------|----------------|
| Application | 链顶 | 接线表 `enable_wire` | Global | 无 | 无（给子 Module 开） | 不跑自己的计算 |
| Module | Application | 有 | Global + Local | 有 | 有 `enable_thread` | `spin()`：`wait` → `run` |
| Process | Module | 无 | 沿 `parent()` 追溯 | 无 | 无 | 父 `Module::run()` 同步调用 |
| Initial | Application | 无 | Global；独有 `init_memory` | 无 | 无 | 不反复跑，只 `init()` 一次 |
| Router | Application | 有 | 无 | 无 | 无 | 某条已有执行流同步调；`spin_once` = `run` |
| Device | Application | 可空 | Global + Local | 无 | **无** | 用户自己的设备循环里调 `run` / `send`；`app.spin()` 跳过 |

默认 mixin 见 [Architecture.md](Architecture.md)。没打开的能力在该类型上不存在。

**Bus 是口，Memory 是槽；有口不必有槽。** 用户只调 `Create*Bus`。`enable_memory` 才是 Bank 宿主。Process / Initial 有 Bus、自己没有 Memory；Module / Device 的 GlobalBus 也落到 App 那一份槽上。Bank 不是用户写的类型。

## Application

链顶。打开 Global Memory、GlobalBus、本实例一份 PortBank。

- 自己无 Trigger、无 `enable_thread`、不占计算线程。
- `init()` 覆盖为走整棵 `init_tree()`。
- `spin()` 只给 `owns_thread()` 为真的**直接子** Module 开框架线程，停机后 join。
- `spin_once()` 按登记顺序对子组件 `spin_once()`。
- 成员是下一层组件：Module、Device、Router、Initial。不罗列各份 GlobalMemory。

选它：进程里的装配根。一个可执行文件通常一个。

## Module

计算单元。Port + Trigger + 框架线程，可有 Local Memory 与两种 Bus。

- A1：Module ⇔ 框架线程 ⇔ Trigger，三者同在。
- 每个 Module 一条框架线程。`Application::spin()` 创建并 join。
- `run()` 是入口，无 Port 参数；读输入用 `this->Port::get<Topic>()`。
- `spin_once()` = `run()`。`spin()` = `wait` → `run` 直到 stop。
- 同线程上的后续计算做成 Process，不要再开 Trigger。

三种 Trigger（见 [Trigger.md](Trigger.md)）：Self / Input / Signal；`Timer` 派生 Self。相机 ioctl 堵在 `run()` 里、由 `spin()` 开线程的，仍是 Module + SelfTrigger，不是 Device。

选它：要框架按时叫醒、一拍算完、可以 `get`/`send`、可以碰 Bus。

## Process

Module 里的一段过程。无 Port、无 Trigger、无 `enable_thread`。

- 只挂 Module，构造收父 Module。
- Bus 沿 `parent()` 追溯到 Module / Application 的 Bank。
- `spin_once` 默认空；父 Module 不自动递归。要跑，必须在父 `run()` 里同步调用。
- 不进 Port 的 1-1 表。

**Algorithm** 是 Process 的变体：模板列出端口类型，只作描述，不接线、不进 PortBank。数据由父 Module `get`/`send` 或函数参数喂入。可替换的数值算法实现仍可不绑 Bus（`IAlgorithm`）。

选它：检测、解算、规划、状态机这些跟在同一条框架线程上的步骤。

## Initial

一次性准备。无 Port、无 Trigger、无线程。

- 只挂 Application。
- 只在 `init()` 跑一次。`run` / `spin` / `spin_once` 保持默认空；`app.spin()` 跳过。
- 可 GlobalBus。**`init_memory` 只能写在本类型上**：建槽并写入初值。Module 只能 `CreateGlobalBus`，不能指定初值。
- `ParaServer` 是它的一种：YAML → `publish` → `init_memory`。

选它：参数、默认模式、不好收进某一个 Module 的共享初值。建议声明在消费者前面，init 先填后绑。

## Router

端口合并 / 分发。有 Port，无 Trigger、无 Bus、无框架线程。

- 现成实现：`DataFanout`、`DataSelector`。
- A5：一对多 / 多对一在 Router 内部 `get` 再 `send`，不把一条 Wire 接到多个 In。
- `spin_once()` = `run()`。`app.spin()` 仍跳过它（无 `enable_thread`）。
- 持续跑必须由某条**已经存在**的执行流同步调用（通常是某个 Module 的 `run()`）。

选它：运行期切 mask / index 的分发与合并。需要读 Bus 再决定出口的，用 Module，不要硬塞成 Router。

## Device

**不能**混 `enable_thread`，因此也没有 Trigger——框架不给它持有线程、不 `spin`、不 join。

除开这一点，Device 与 Module 一致：可有 Port，有 Local Memory，有 GlobalBus / LocalBus。`init()` 里同样 `this->GlobalAccess::CreateGlobalBus` / `this->LocalAccess::CreateLocalBus`。没有 `init_memory`（那是 Initial 的）。Port 可为空（只写 Bus 的串口）。

- 同样是 `IPlugin`，同样登记到 Application，同样 `app.init()` 走到它。
- 有 Port 时按 Topic 1-1 接线，进 `check_application`。
- 同样 `run()` 是一拍：`send` / `get` / Bus 写法和 Module 相同。
- 同样出现在结构图里，`layer` 为 `Device`。JSON **没有** `"thread"`，因为那只表示框架线程；会有 `"port"`、`"memory.local"`、`"bus.global"`、`"bus.local"`。

不要为 Device 发明第二套生命周期。它只是没有框架线程的 Module 能力包（去掉 Trigger / `enable_thread`）。

设备 SDK 若自己有循环，那是用户代码，不是层级能力。那条循环里可以 `send`、写 Bus，或调自己的 `run()` 当一拍；禁止去调别的 Module 的 `run()`。换手：`send` → Wire 门铃 → 下游 **Module + InputTrigger**。`app.spin_once()` 不替 Device 调 `run()`，以免和用户循环叠跑；同步测试可以自己调 `run()` 出一拍。`request_stop` 里用户停 SDK 并 join。

选它：执行流在 SDK / 驱动手里，但仍要往框架 `send` 或写 GlobalMemory 的源头（相机、串口）。

## 怎么选

1. 要不要框架线程按时 `wait` → `run`？要 → **Module**。同线程后续步骤 → **Process**。
2. 只在启动填一次共享初值？→ **Initial**。
3. 只做端口一对多 / 多对一，不碰 Bus、不占线程？→ **Router**。
4. 执行流在 SDK / 驱动手里，要 `send` 或写 Bus，但不要框架线程？→ **Device**。
5. 装配根 → **Application**。

禁止（详见公理）：

- Device / Router / Initial / Process / Application 混 `enable_thread` 或 `enable_trigger`。
- 把 Process 做成 Application 的子组件，与 Module 平级。
- Module / Device 上调 `init_memory`。
- 自持的设备循环调用其它 Module 的 `run()`。
- 未 `Application::init()` 就 `run` / `spin` / `spin_once`。
