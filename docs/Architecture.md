# 总体架构

TACT：**Topics Are Compile-time Types.** 命名空间 `tact`。

公理与定义见 [Axioms.md](Axioms.md)。六种层级的特点见 [Layers.md](Layers.md)。本文约束分层与术语。数据流见 [Dataflow.md](Dataflow.md)，触发见 [Trigger.md](Trigger.md)，封装见 [Encapsulation.md](Encapsulation.md)，线程持有见 [Thread.md](Thread.md)。业务工程的 Methods / Modules / Application 目录约定见 [ProjectLayers.md](ProjectLayers.md)。

装配细节只在 Encapsulation。通信细节只在 Dataflow。何时一拍 `run` 只在 Trigger。谁持有内核线程只在 Thread。`init` / `init_tree` / `spin` / `spin_once` / `struct_info` / `struct_symbol` / `struct_for_view` 是 IPlugin 的装配与生命周期，不进 send/get。构造 → `app.init()` → 才允许 `run` / `spin`。

## 组件

**装配单位都是组件**：`IPlugin`，经 `Plugin<Parent, Layer, 能力...>` 打开一组能力。App / Module / Process / Initial / Router / Device 是同一类事物的不同层级，不是多套对象模型。定义见 [Axioms.md](Axioms.md)。

- **是组件**：App、Module、Process、Initial、Router、Device。能被上一层包含。
- **不是组件**：Port、Trigger、Memory、Bus、Wire、Highest。它们是能力、实现细节或哨兵。
- **链条**：`Highest`（无实例）→ Application → Module | Device | Router | Initial。**Process 只挂 Module，与 Module 不平级。** `parent()` 得直接上层，`highest()` 得链顶 Application。Plugin 构造时把子组件登记到父节点，供 `init_tree` / `spin` / `struct_info` 递归；子表不是用户 API。
- **层级标签**：`layer::Application` / `layer::Module` / `layer::Process` / `layer::Initial` / `layer::Router` / `layer::Device`。
- **能力**：`enable_port` / `enable_trigger` / `enable_thread` / `enable_memory<Global|Local>` / `enable_bus<Derived, Global|Local>` / `enable_wire`。未打开的能力在该类型上不存在。能力函数只在对应 enable_* 上。
- **Memory** 是 `enable_memory` 产生的功能，不是第四层组件。用户不写 `GlobalMemory` / `LocalMemory` 成员；第一次 `host.CreateGlobalBus<Type, Topic>()` / `CreateLocalBus` 时在对应 Bank 里懒创建。**Bus 是口，Memory 是槽；有口不必有槽。** `enable_bus` 只提供 `Create*Bus`；槽落在带 `enable_memory` 的祖先上。Process / Initial 有 Bus、自己没有 Bank。用户入口只有 `Create*Bus`，Bank 不是用户写的类型。
- **线程**：只有 Module 的线程由框架创建和 join。Trigger 只存在于有框架线程的 Module。Device 可有自持线程，框架看不见。见 [Thread.md](Thread.md)。

默认能力包：

| 层级 | 默认 mixin |
|------|------------|
| App | `enable_memory<Global>` + `enable_bus<Application, Global>` + `enable_wire` |
| Module | `enable_port` + `enable_trigger` + `enable_thread` + `enable_memory<Local>` + 两种 `enable_bus` |
| Process / Algorithm | 两种 `enable_bus`（无 Port、无 Trigger、无 Memory 能力，沿 `parent()` 追溯） |
| Initial | `enable_bus<Global>`（Parameter / ParaServer 是种；无 Port、无 Trigger、无线程；仅它有 `init_memory`） |
| Router | `enable_port`（DataFanout / DataSelector；无 Trigger、无线程） |
| Device | `enable_port`（Ports 可空）+ `enable_memory<Local>` + 两种 `enable_bus`（无 Trigger、无 `enable_thread`） |

`CreateGlobalBus` 是 `enable_bus<Derived, Global>` 的成员，落到带 `enable_memory<Global>` 的组件上创建槽。`CreateLocalBus` 是 Local 成员。只有 Global 能力的 App 没有 `CreateLocalBus`。有 `enable_bus` 不等于本节点有 Bank：Module / Device 的 GlobalBus 追溯到 App；Process 的 LocalBus 追溯到父 Module / Device。

## core 与现成实现

`tact/` 分成概念层和现成实现，具体业务放在框架之外（`examples/` 和用户自己的模块）。依赖只能自上而下：业务 → component / memory / trigger / port → core，业务也可以直接依赖 core。component 可以 include `tact/port/`；port / memory / trigger 互不 include。

| 层 | 放什么 | 判定 |
|----|--------|------|
| core | 概念：Plugin / Layer / enable_*、Bus 接口、`imemory`、`memory_bank`、`IPort`、`check/`、Trigger 契约类、`data/` | 没有它框架不成立，换任何业务都不用改它 |
| component | `Application` / `Module` / `Process` / `Algorithm`、`Initial`、`Parameter` / `ParaServer`、`Server`、`Router` / `DataFanout` / `DataSelector`、`Device`；`impl/param_store.hpp` | 现成组件 |
| port | `InPort` / `OutPort`、`RequestPort` / `ResponsePort`、`PortBank`、`enable_wire` | 现成端口 |
| memory | `GlobalMemory` / `LocalMemory`、`memory.hpp` | 现成存储 |
| trigger | `Timer`、`InputTrigger<Topic>`；`impl/task_loop.hpp` | 现成触发器 |
| 业务 | `examples/`、装甲板识别、EKF 等 | 不进 `tact/` |

用户入口是 [`tact/tact.hpp`](../tact/tact.hpp)。core 不得 `#include "tact/component` / `"tact/memory` / `"tact/trigger` / `"tact/port` / `"tact/tact.hpp"`（不含 `tact/core/memory`、`tact/core/trigger`、`tact/core/port`）。component / memory / trigger 不得互相 include；port 不得 include 那三份。也不得 include 总头，也不得依赖 `examples/` 或 `tests/`。

默认 Memory 通过 core 里声明、memory 目录里定义的 trait 注入：

- `global_memory_impl<Type, Topic>` / `local_memory_impl<Type, Topic>` 在 [`tact/core/memory/memory_bank.hpp`](../tact/core/memory/memory_bank.hpp) 只声明。
- [`tact/memory/global_memory.hpp`](../tact/memory/global_memory.hpp) 补定义，默认时间表容量 16；`LocalMemory` 同理。
- `CreateGlobalBus` 的翻译单元必须见到 `tact/memory/memory.hpp`（`#include "tact/tact.hpp"` 已带上）。漏 include 时 `memory_bank` 会 static_assert 提示该路径。

Trigger 契约类留在 core（`ITrigger` / `SelfTrigger` / `SignalTrigger`）。带 `DriveTopic` 的 Trig 由 core 的 `enable_trigger` 听对应 InPort。`Timer`、`InputTrigger<Topic>` 与 `TaskLoop` 在 `tact/trigger/`。`Application` / `Module` / `Process` / `Algorithm` / `Device` 在 `tact/component/`；用户仍可用 `Plugin<...>` 自己拼一套。

## 术语

用户 API 三套，不要混用：

| 名字 | 用户看见 | 实现 | 干什么 |
|------|----------|------|--------|
| 直连 | `InPort` / `OutPort` | Wire | 跨 Module 管线，1-1，无记忆、无损失 |
| 跨 Module 存储 | `GlobalBus<Type, Topic> *` | `GlobalMemory<Type, Topic>`（Bank 懒创建） | 坐标系、底盘等，有戳、查表 |
| 模块内存储 | `LocalBus<Type, Topic> &` | `LocalMemory<Type, Topic>`（Bank 懒创建） | 状态机等，当前槽、不查时间 |

`GlobalMemory : GlobalBus`，`LocalMemory : LocalBus`。槽不在访问口类型上。`IMemory` 只是存储设计基类，不是用户写的类型。`IAlgorithm` 是可替换算法的业务基类。`Algorithm` 是 Process 的变体，模板列出端口类型但不接线。

下文若写「不是 ROS / DDS 总线」，指网络中间件，不是类型 `GlobalBus` / `LocalBus`。

## 目标

面向 RoboMaster 机载视觉：单进程、高频率、低延迟。整体是一套模块化计算框架。

数据三条路：

- **直连**：Module 经 `enable_port` 公开继承 `InPort<Type, Topic>` / `OutPort<Type, Topic>`。Application 按 Topic 接成 **Wire**。数据直接转移，**无记忆、无损失**。不进 Memory。入口是 `run`。
- **跨 Module 存储**：有 GlobalBus 能力的组件写 `GlobalBus<Type, Topic> *`。`init()` 里 `host.CreateGlobalBus<Type, Topic>()`，落到 App 的 `enable_memory<Global>`。查时间可能有损失。带初值用 Initial 的 `init_memory`。
- **模块内存储**：有 LocalBus 能力的组件写 `LocalBus<Type, Topic> *`。`init()` 里 `host.CreateLocalBus<Type, Topic>()`，落到 Module 的 `enable_memory<Local>`。Local **也是 Bus**，作用域不同。

它不是通信中间件，不是 ROS / DDS，也不是跨进程/跨机器的总线。需要出进程时，在边界上另做适配，不把网络语义做进 GlobalMemory。

## 计算分层

从外到内。App 层组件带全局 Memory 与 `enable_wire`，再**组合**下一层 Module 组件。每个 Module / Process 构造时收 `Parent &`。Module 经 mixin 带 Trigger 与端口；`run` 是入口，无 Port 参数。相同 Port Topic 的 In/Out 由 `check_application` 在编译期校验 1-1，Module 构造时登记到本 Application 的 PortBank 配成 Wire。Process **没有 Port**，经 `parent()` 追溯 Bus。见 [Encapsulation.md](Encapsulation.md)。

```mermaid
flowchart TB
  subgraph application [Application]
    GB[enable_memory Global]
    subgraph modA [ModuleA]
      TrigA[enable_trigger]
      BusA[enable_bus Global]
      LocA[enable_bus Local]
      subgraph procA [Process]
        ProcA[run]
        AlgoA[Algorithm]
        ProcA --> AlgoA
      end
      LBA[enable_memory Local]
      BusA -.-> GB
      LocA -.-> LBA
      LBA -.->|"CreateLocalBus"| ProcA
    end
    subgraph modB [ModuleB]
      TrigB[enable_trigger]
      BusB[enable_bus Global]
      LocB[enable_bus Local]
      subgraph procB [Process]
        ProcB[run]
        AlgoB[Algorithm]
        ProcB --> AlgoB
      end
      LBB[enable_memory Local]
      BusB -.-> GB
      LocB -.-> LBB
      LBB -.->|"CreateLocalBus"| ProcB
    end
    subgraph modC [ModuleC]
      TrigC[enable_trigger]
      subgraph procC [Process]
        ProcC[run]
        AlgoC[Algorithm]
        ProcC --> AlgoC
      end
    end
    modA -->|"Port Wire"| modB
    modB -->|"Port Wire"| modC
  end
```

| 层 | 职责 |
|----|------|
| Application | `Plugin<Highest, layer::Application, enable_memory<Global>, enable_bus<Application, Global>, enable_wire>`。组合各 Module / Device / Router / Initial，构造时全部收 `*this`。Port 登记到本实例 PortBank，不手写 `connect()`。`init()` 串行走整树。`spin_once` / `spin` / `struct_info` 在 IPlugin 上。派生 App 里写 `static_assert(check_application<带 PortsTuple 的组件...>())`。见 [Encapsulation.md](Encapsulation.md)。 |
| Module | `Module<Parent, Trig, Ports...>`。入口是无参 `run`。一律混 `enable_thread`。mixin 调用必须写 `this->Port::get<Topic>()` / `this->Port::send<Topic>()` / `this->Trigger::period()`；Bus 绑定用 `CREATE_GLOBAL_BUS(slot)`。见 [Encapsulation.md](Encapsulation.md)。 |
| Trigger | Module 框架线程的停车位。`enable_trigger<Derived, Trig>` 只存在于 Module。契约：自触发、输入、信号触发；预设 `InputTrigger<Topic>` 听该 InPort。见 [Trigger.md](Trigger.md)、[Axioms.md](Axioms.md)。 |
| enable_thread | 声明框架线程。只有 Module 可混入。`Application::spin()` 只给带此能力的直接子组件开线程并 join。见 [Thread.md](Thread.md)。 |
| Device | `Device<Parent, Ports...>`。Port（可空）+ Local Memory + 两种 Bus。无 Trigger，无 `enable_thread`。设备循环在用户代码里起，由用户在 `request_stop` 里停并 join。见 [Axioms.md](Axioms.md)、[Layers.md](Layers.md)。 |
| Initial | `Initial<Parent>`。无 Port、无 Trigger、无线程。只在 `init()` 跑一次。`init_memory` 创建带初值的 GlobalMemory。现成 `Parameter`；YAML 用 `ParaServer`。 |
| Task | 即 `run` 及其内部 Process。状态机 idle / busy / shutdown 在 Trigger。框架线程只看 `enable_thread`。输入 / 信号用 `TaskLoop`。不是独立抽象类。 |
| Process | `Process<Parent>`。Module 里的一段过程。无 Port、无 Trigger、无 `enable_thread`。`parent()` 追溯。由父 `run()` 同步调用。 |
| Algorithm | `Algorithm<Parent, Ports...>`。Process 的变体。模板列出端口类型，不 `enable_port`、不进 PortBank。 |

不允许为了给某个算法喂数据，去改整条函数调用链。沿管线的数据从 Port 进来；坐标系经 Module 上的 GlobalBus 取，再作为值传给 Process / Algorithm；状态机由 Process 从 LocalBus 取。

## 数据分层

```
Port / Wire              1-1 直连。用户写 InPort/OutPort，实现是 Wire。无记忆、无损失
GlobalBus / GlobalMemory 用户写 GlobalBus*；init 里 CreateGlobalBus。有戳、查表
LocalBus / LocalMemory   用户写 LocalBus*；init 里 CreateLocalBus。当前槽、不查表
PrivateData              与某个 Process 一一对应的私有状态（只存在于设计）
```

```mermaid
flowchart LR
  subgraph application [Application]
    subgraph modA [ModuleA]
      ProcA[Process]
      AlgoA[IAlgorithm]
      LBA["LocalMemory"]
      PrivA[PrivateData设计态]
      ProcA --> AlgoA
      ProcA -->|"参数"| ProcA2[下一 Process]
      LBA -.->|"CreateLocalBus"| ProcA
      ProcA -.-> LBA
      ProcA -.->|"不进存储不必实现类型"| PrivA
    end
    GB["GlobalMemory"]
    subgraph modB [ModuleB]
      ProcB[Process]
      AlgoB[IAlgorithm]
      LBB["LocalMemory"]
      PrivB[PrivateData设计态]
      ProcB --> AlgoB
      LBB -.->|"CreateLocalBus"| ProcB
      ProcB -.-> LBB
      ProcB -.->|"不进存储不必实现类型"| PrivB
    end
    modA -->|"Port Wire"| modB
    GBus[GlobalBus]
    GBus -.-> GB
    ProcA -.-> GBus
    ProcB -.-> GBus
  end
```

- **Port / Wire**：`InPort<Type, Topic>` / `OutPort<Type, Topic>` 一对一。实现边是 Wire。数据直接转移。交到的就是发出的那份句柄，无记忆、不查时间、不进存储。Process 之间没有 Port。
- **GlobalBus / GlobalMemory**：同一对象：`GlobalMemory` 继承 `GlobalBus`。组件成员是 `GlobalBus<Type, Topic> *`。`init()` 里第一次 `host.CreateGlobalBus<Type, Topic>()` 时在 App 的 Bank 创建。有记忆，必须带时间戳并查时间表。典型：坐标系、底盘状态。没有 GlobalBus 能力的组件不能碰。带初值只能用 Initial 的 `init_memory`。
- **LocalBus / LocalMemory**：同一对象：`LocalMemory` 继承 `LocalBus`。也是 Bus，作用域是本 Module。`init()` 里第一次 `host.CreateLocalBus<Type, Topic>()` 时在 Module 的 Bank 创建。有记忆，可以无时间戳、不查时间表。典型：状态机。
- **PrivateData**：与 Process 一一对应，是该 Process 的私有状态，**不进 LocalMemory / GlobalMemory、也不是 Port**。只出现在设计图里，框架不实现该类型。写代码时就是 Process 的成员。

函数临时量既不进存储，也不叫 PrivateData；进 Port 时应 `std::move` 或送 `DataHandle`，左值 `send` 会拷贝并打 deprecated warning。

## 设计原则

编译期 `check_application` 按 Port Topic 校验一对 `InPort` / `OutPort`；运行时在该 Application 的 PortBank 上配对成 Wire。初始化不手写 Memory 成员；有 Bus 能力的组件在 `init()` 里 `Create*Bus`。运行时走最短数据访问路径。

取舍顺序，前者压过后者：

1. 数据正确与线程安全
2. 有效载荷零拷贝：热路径 `send(T&&)` 或 `send(DataHandle)`；Fanout / Selector 共享句柄。左值 `send` 会拷 `T` 并 deprecated warning
3. 低延迟与低抖动
4. 内存使用可控
5. 编译期类型安全
6. 开放和扩展灵活
7. 实现简单、可维护

Port 通路必须无损失。经 GlobalBus 读 GlobalMemory 时允许付出查时间的代价。不为了「设计模式」而设计模式。不为尚未出现的需求引入过度抽象。使用 C++17 或更高，初期不依赖 ROS、DDS 等大型通信框架。

## 初始化与热路径

GlobalMemory / LocalMemory 不是每帧数据流都要经过的控制器。每一份共享量一个实例，由 Bank 按 Topic 懒创建。细节见 Encapsulation。

**初始化**：

1. 各 Module / Router / Device 经 `enable_port` 公开继承 `InPort` / `OutPort`。同一 Port Topic 恰好一对。用户不写 `connect()`、不写 Wire；派生 App 里 `static_assert(check_application<带 PortsTuple 的组件...>())`。构造后把端口登记到本 App 的 PortBank。
2. App 层组件带 `enable_memory<Global>` 与 `enable_wire`。每个 Module 构造收父 App（`camera(*this)`）。`init()` 写 `CREATE_GLOBAL_BUS(slot)` / `CREATE_LOCAL_BUS(slot)`，绑到指针或默认可空的句柄。缺能力则编译失败。`app.init()` 串行走整树后才允许 run。
3. Process 只带两种 `enable_bus`，构造 `process(parent)`，用 `parent()` 追溯。不写 Memory 成员。不接线。Create*Bus 同样写在 `init()`。
4. Initial 只挂 Application。带初值的槽用 `init_memory<Type, Topic>(value)`。Device 自持线程在 `init()` 里起。

**运行时**：

- 直连：`run` 无 Port 参数。`get<Topic>()` / `send<Topic>` 来自 `enable_port`。经 Wire 交给该 Port Topic 上唯一的 `InPort`。无查找、无时间表、无损失。不扇出。
- GlobalBus（即那份 GlobalMemory）：`gimbal->at(t)` 精确匹配。可能 miss，或付出查表延迟。
- LocalBus（即那份 LocalMemory）：`fsm->get()` 读当前值，不查时间表。

禁止在热路径上按名字或字符串哈希查找 Topic、用 RTTI 转型读样本、把 GlobalMemory 当 Port 的中转。

## 类型角色

细节在数据流机制一章展开。这里只固定「各自是什么」：

| 类型 | 角色 |
|------|------|
| Topic | 标签。Port 上表示谁连谁；GlobalBus / LocalBus 上表示哪一份存储。两套不要混用。 |
| IPlugin | 组件基类。用户虚函数：`init`（一次性）、`run`（一拍）、`spin_once` / `spin`（生命周期）、`request_stop`。`init_tree` 非虚，链顶 `Application::init()` 调用。诊断：`struct_info`（可读）、`struct_symbol`（mangled）、`struct_for_view`（可视化 JSON）。`info` 已弃用。子表、层级标签、端口收集不是 public。Port/Memory/Trigger 热路径仍无虚函数。 |
| Highest | 链顶哨兵。不是组件，没有实例。Application 的 ParentType。 |
| Plugin | `Plugin<Parent, Layer, Mixins...>`。聚合 IPlugin 与各 enable_*。`parent()` / `highest()`。 |
| enable_memory | `enable_memory<Global>` → `memory<Type, Topic>()`；`enable_memory<Local>` → `local<Type, Topic>()`。 |
| enable_bus | `CreateGlobalBus` / `CreateLocalBus` 成员。沿 `parent()` 追溯到对应 Memory。 |
| enable_wire | Application 的接线能力。持有本实例 PortBank。不是第四层组件。 |
| PortBank | 按 Topic 登记唯一 Out / In。用户不写这个类型。两个 Application 各有一份。 |
| Module | `Module<Parent, Trig, Ports...>`。以无参 `run` 为契约。构造时把端口登记到 `highest()` 的 PortBank。 |
| IPort | 直连概念。只有 Type / Topic。无锁、无槽。现成实现在 `tact/port/`。 |
| Port | 流水线 `InPort` / `OutPort`（`send` / `get`，覆盖最新）；可靠 `RequestPort` / `ResponsePort`（`take` / `deliver`，槽深 1）。同一 Topic 两端必须同种。 |
| Server | 现成 Module。`RequestPort` 收请求，`serve` 后 `ResponsePort` deliver 回复。与 ParaServer 不同（参数发布 vs 请求-应答）。 |
| Parameter | 现成 Initial 组件，不是 Module。`publish` 把初值写入 GlobalBus。无 Port、无线程。 |
| ParaServer | `Parameter` 的一种。`init()` 里把 YAML 经 `publish` 写进 GlobalBus。无 Port、无线程。 |
| Router | 现成组件基类，`layer::Router`。有 Port，无 Trigger、无线程。`DataFanout` 分发，`DataSelector` 合并。 |
| Device | 现成组件基类，`layer::Device`。Port（可空）+ Local Memory + 两种 Bus。无 Trigger、无 `enable_thread`。框架不开线程。 |
| Wire | Port 按 Topic 配对后的实现边。用户 API 看不见，也不声明 `Wire<Id>`。根在 Application 的 PortBank，不是进程级表。 |
| check_application | 编译期从带 `PortsTuple` 的组件（Module / Router / Device）收齐端口，校验 Topic 1-1 且 Type 相同。须在派生 App 里 `static_assert`。 |
| run | 一拍计算。IPlugin 虚函数，默认空；用户 Module::run() 覆盖。无 Port 参数。不要叫 main。 |
| init / init_tree | 一次性准备。`init()` 虚、默认空。`init_tree()` 先本节点再子树；链顶 `Application::init()` 走完后才允许 run / spin。 |
| spin_once | Application：按登记顺序对每个子组件调 `spin_once`。Module / Router：只调 `run()`，不自动跑 Process。Device / Initial / Process：默认空。未 init 抛 `logic_error`。 |
| spin | Application：给混了 `enable_thread` 的直接子组件各开一条线程跑 `spin()`，阻塞到 `request_stop`。Module：`wait` → `run` 循环（同 TaskLoop）。Initial / Router / Device / Process 不占框架线程。见 [Thread.md](Thread.md)。 |
| struct_info | 多行字符串：App/Module/Process 树 + 链顶 Port 数据流。类型名 demangle，方便人读。 |
| struct_symbol | 同结构，类型名用 `typeid().name()` 原串（如 `N9port_line14GenerateModuleE`）。 |
| struct_for_view | JSON：节点 `id` / `layer` / `name` / `symbol` / `capabilities` / `trigger` / `ports` / `buses` / `memories` / `children`。链顶 `links`：`kind=port` 为 1-1 实线，`kind=bus` 为 host 与 clients。消费方 [`tact/tools/view_struct.py`](../tact/tools/view_struct.py)。编译时写到 `build/struct/`。 |
| info | 已弃用，等价 `struct_info`。 |
| ITrigger | 触发设计基类。热路径无虚函数。`wait` / `request_stop` 在组件上。 |
| enable_trigger | `enable_trigger<Derived, Trig>`。Trig 带 `DriveTopic` 时 `wait` 转到 `wait_for_input<DriveTopic>`。 |
| TaskLoop | Input / Signal 的内核循环：`wait` → `run`，直到 `request_stop`。SelfTrigger 不要用。 |
| SelfTrigger | 自触发。框架不管 wait；相机/串口自己循环。 |
| Timer | `Timer<Count, Period=milli>`，SelfTrigger 派生。`Period` 可以是 ratio 或 chrono duration。`Timer<2>` / `Timer<2, milliseconds>` 为 2ms，`Timer<1, ratio<1>>` / `Timer<1, seconds>` 为 1s。用户 `run()` 必须写 `this->Trigger::period()`。 |
| InputTrigger | 预设。`InputTrigger<Topic>`，`DriveTopic = Topic`。`wait` 听该入端（`InPort` 或 `RequestPort`）的 generation。 |
| SignalTrigger | 信号触发。Module 公开 `notify()`；`wait` 可跨线程被叫醒。 |
| IMemory | 存储设计基类。热路径无虚函数。不是用户写的成员类型。 |
| GlobalBus | `GlobalBus<Type, Topic> *`。跨模块访问口。与对应 GlobalMemory 是同一对象。`put(t,h)` / `at(t)`。 |
| LocalBus | `LocalBus<Type, Topic> &`。模块内访问口。与对应 LocalMemory 是同一对象。`put(h)` / `get()`。 |
| GlobalMemory | `GlobalMemory<Type, Topic>`。Bank 懒创建。继承 GlobalBus。用户不写这个类型。 |
| LocalMemory | `LocalMemory<Type, Topic>`。Bank 懒创建。继承 LocalBus。用户不写这个类型。 |
| Channel | 某一份 GlobalMemory 内部的时间表，不是用户 API，也不是 Port。 |
| DataHandle | 类内成员与存储共享量用的只读句柄。零拷贝指 move 进槽或共享 `shared_ptr`，不拷 `T`。 |
| Process | `Process<Parent>`。无 Port、无 Trigger、无线程。`parent()` 追溯。由父 Module `run()` 同步调用。 |
| Algorithm | `Algorithm<Parent, Ports...>`。Process 的变体。端口列表只描述，不接线。 |
| IAlgorithm | 可替换算法的业务基类。派生类不绑 Bus / Memory。 |
