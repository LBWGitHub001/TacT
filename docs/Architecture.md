# 总体架构

[文档首页](api/index.html) · [API 参考](api/index.html#api) · [类型与能力索引](api/symbols.html)

TACT：**Topics Are Compile-time Types.** 命名空间 `tact`。

公理与定义见 [Axioms.md](Axioms.md)。六种层级的特点见 [Layers.md](Layers.md)。本文约束分层与术语。数据流见 [Dataflow.md](Dataflow.md)，触发见 [Trigger.md](Trigger.md)，封装见 [Encapsulation.md](Encapsulation.md)，线程持有见 [Thread.md](Thread.md)。业务工程的 Methods / Modules / Application 目录约定见 [ProjectLayers.md](ProjectLayers.md)。

## 2.0 核心机制：诊断

[诊断与错误码设计规范](Diagnostics.md)定义编译期契约、静态风险、启动校验和运行观测。完整装配描述是全应用检查的前提。尚未覆盖的依赖应明确标记为未验证。

在所有子组件完成 init 后，Application 按实例沿 Listen 指定的输入反向查找生产者。遇到已发布的版本就停止追踪，重复遇到同一等待节点则报 E6001。普通数据输入不参与这条等待链。

Application 从首个组件推导共同宿主，自动构造所有直接组件并传入宿主引用。每种类型只能列一次。框架在编译期解析 Depends 和端口。先满足显式依赖，再优先构造上游，条件相同时按声明顺序选择。初始化沿用构造顺序，销毁顺序相反。嵌套的 Process 由所属 Module 持有。用 getComponent 按类型访问同一应用中的实例。

### Application 怎样排序

例如 `Application<Sink, Relay, Source>` 中，Source 发布 A，Relay 读取 A 并发布 B，Sink 读取 B。即使 Sink 最先写入类型列表，构造与初始化仍按 Source → Relay → Sink 执行。由 Timer 主动读取的输入也参与排序。

每一步先排除 Depends 尚未满足的组件。在其余组件中，优先选取所有输入生产者都已构造的第一个组件。如果数据反馈使所有候选都有尚未构造的上游，则选取首个满足 Depends 的候选。没有这样的候选表示显式依赖成环，编译失败。检查首个唤醒事件的 E6001 仍独立执行。

构造次序不控制工作线程的运行先后。框架无法从函数体推断 SDK 回调、总线读写和参数初始化之间的业务约束。需要保证某组件先初始化时，用 Depends 明确表达。组件之间的 getComponent 引用在全部构造后绑定，最早在 init 中使用。

## 组件

**装配单位都是组件**：`IPlugin`，经 `Plugin<Parent, Layer, 能力...>` 打开一组能力。App / Module / Process / Initial / Router / Device 是同一类事物的不同层级，不是多套对象模型。定义见 [Axioms.md](Axioms.md)。

- **是组件**：App、Module、Process、Initial、Router、Device。能被上一层包含。
- **不是组件**：Port、Trigger、Memory、Bus、Wire、Highest。它们是能力、实现细节或哨兵。
- **链条**：`Highest`（无实例）→ Application → Module | Device | Router | Initial。**Process 只挂 Module，与 Module 不平级。** `parent()` 得直接上层，`highest()` 得链顶 Application。Plugin 构造时把子组件登记到父节点，供 `init_tree` / `spin` / `struct_info` 递归；子表不是用户 API。
- **能力组合**：各层默认能力与模板声明见 [组件与装配](api/components.html)。
- **线程**：只有 Module 的线程由框架创建和 join。Trigger 只存在于有框架线程的 Module。Device 可有自持线程，框架看不见。见 [Thread.md](Thread.md)。

## core 与现成实现

`tact/` 分成概念层和现成实现，具体业务放在框架之外（`examples/` 和用户自己的模块）。依赖只能自上而下：业务 → component / memory / trigger / port → core，业务也可以直接依赖 core。component 可以 include `tact/port/`；port / memory / trigger 互不 include。

| 层 | 放什么 | 判定 |
|----|--------|------|
| core | 概念：Plugin / Layer / enable_*、Bus 接口、`imemory`、`memory_bank`、`IPort`、`check/`、Trigger 契约类、`data/` | 没有它框架不成立，换任何业务都不用改它 |
| component | `Application` / `Module` / `Process`、`Initial`、`Parameter`、`Server`、`Router` / `DataFanout` / `DataSelector`、`Device`；`ParamTable` | 现成组件 |
| port | `InPort` / `OutPort`、`RequestPort` / `ResponsePort`、`PortBank`、`enable_wire` | 现成端口 |
| memory | `GlobalMemory` / `LocalMemory`、`memory.hpp` | 现成存储 |
| trigger | `Timer`、`InputTrigger<Topic>`；`impl/task_loop.hpp` | 现成触发器 |
| 业务 | `examples/`、装甲板识别、EKF 等 | 不进 `tact/` |

用户入口是 [`tact/tact.hpp`](../tact/tact.hpp)。core 不得 `#include "tact/component` / `"tact/memory` / `"tact/trigger` / `"tact/port` / `"tact/tact.hpp"`（不含 `tact/core/memory`、`tact/core/trigger`、`tact/core/port`）。component / memory / trigger 不得互相 include；port 不得 include 那三份。也不得 include 总头，也不得依赖 `examples/` 或 `tests/`。

默认 Memory 通过 core 里声明、memory 目录里定义的 trait 注入：

- `global_memory_impl<Type, Topic>` / `local_memory_impl<Type, Topic>` 在 [`tact/core/memory/memory_bank.hpp`](../tact/core/memory/memory_bank.hpp) 只声明。
- [`tact/memory/global_memory.hpp`](../tact/memory/global_memory.hpp) 补定义，默认时间表容量 16；`LocalMemory` 同理。
- `CreateGlobalBus` 的翻译单元必须见到 `tact/memory/memory.hpp`（`#include "tact/tact.hpp"` 已带上）。漏 include 时 `memory_bank` 会 static_assert 提示该路径。

Trigger 契约类留在 core（`ITrigger` / `SelfTrigger` / `SignalTrigger`）。带 `DriveTopic` 的 Trig 由 core 的 `enable_trigger` 听对应 InPort。`Timer`、`InputTrigger<Topic>` 与 `TaskLoop` 在 `tact/trigger/`。`Application` / `Module` / `Process` / `Device` 在 `tact/component/`；用户仍可用 `Plugin<...>` 自己拼一套。

## 术语

用户 API 三套，不要混用：

| 名字 | 用户看见 | 实现 | 干什么 |
|------|----------|------|--------|
| 直连 | `InPort` / `OutPort` | Wire | 跨 Module 管线，1-1，不保留历史，慢消费者可能跳帧 |
| 跨 Module 存储 | `GlobalBus<Type, Topic> *` | `GlobalMemory<Type, Topic>`（Bank 懒创建） | 坐标系、底盘等，有戳、查表 |
| 模块内存储 | `LocalBus<Type, Topic> &` | `LocalMemory<Type, Topic>`（Bank 懒创建） | 状态机等，当前槽、不查时间 |

`GlobalMemory : GlobalBus`，`LocalMemory : LocalBus`。槽不在访问口类型上。`IMemory` 只是存储设计基类，不是用户写的类型。算法由业务代码自行管理。TacT 的组件树止于 Process，算法对象不参与注册、调度或结构导出。

下文若写「不是 ROS / DDS 总线」，指网络中间件，不是类型 `GlobalBus` / `LocalBus`。

## 目标

面向 RoboMaster 机载视觉：单进程、高频率、低延迟。整体是一套模块化计算框架。

数据三条路：

- **直连**：Module 经 `enable_port` 公开继承 `InPort<Type, Topic>` / `OutPort<Type, Topic>` / `StrictOutPort<Type, Topic>`。Application 按 Topic 接成 **Wire**。数据直接转移，**不保留历史，慢消费者可能跳帧**。不进 Memory。入口是 `run`。默认 `OutPort` 允许无订阅者（启动报 `TACT-W1011`），强依赖消费者的出口使用 `StrictOutPort`（缺订阅者报 `TACT-E1002`）。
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
      end
    end
    modA -->|"Port Wire"| modB
    modB -->|"Port Wire"| modC
  end
```

| 层 | 职责 |
|----|------|
| Application | `Plugin<Highest, layer::Application, enable_memory<Global>, enable_bus<Application, Global>, enable_wire>`。组合各 Module / Device / Router / Initial，构造时全部收 `*this`。Port 登记到本实例 PortBank，不手写 `connect()`。`init()` 串行走整树。`spin_once` / `spin` / `struct_info` 在 IPlugin 上。应用根使用 `tact::Application<直接子组件...>`。见 [Encapsulation.md](Encapsulation.md)。 |
| Module | `Module<Parent, Trig, Ports...>`。入口是无参 `run`。一律混 `enable_thread`。mixin 调用必须写 `this->Port::get<Topic>()` / `this->Port::send<Topic>()` / `this->Trigger::period()`；Bus 绑定用 `CREATE_GLOBAL_BUS(slot)`。见 [Encapsulation.md](Encapsulation.md)。 |
| Trigger | Module 框架线程的停车位。`enable_trigger<Derived, Trig>` 只存在于 Module。契约：自触发、输入、信号触发；预设 `InputTrigger<Topic>` 听该 InPort。见 [Trigger.md](Trigger.md)、[Axioms.md](Axioms.md)。 |
| enable_thread | 声明框架线程。只有 Module 可混入。`Application::spin()` 只给带此能力的直接子组件开线程并 join。见 [Thread.md](Thread.md)。 |
| Device | `Device<Parent, Ports...>`。Port（可空）+ Local Memory + 两种 Bus。无 Trigger，无 `enable_thread`。设备循环在用户代码里起，由用户在 `request_stop` 里停并 join。见 [Axioms.md](Axioms.md)、[Layers.md](Layers.md)。 |
| Initial | `Initial<Parent>`。无 Port、无 Trigger、无线程。只在 `init()` 跑一次。`init_memory` 创建带初值的 GlobalMemory。 |
| Task | 即 `run` 及其内部 Process。状态机 idle / busy / shutdown 在 Trigger。框架线程只看 `enable_thread`。输入 / 信号用 `TaskLoop`。不是独立抽象类。 |
| Process | `Process<Parent>`。Module 里的一段过程。无 Port、无 Trigger、无 `enable_thread`。`parent()` 追溯。由父 `run()` 同步调用。 |

不允许为了给某个算法喂数据，去改整条函数调用链。沿管线的数据从 Port 进来；坐标系经 Module 上的 GlobalBus 取，再作为值传给 Process；状态机由 Process 从 LocalBus 取。

## 数据分层

```
Port / Wire              1-1 直连。用户写 InPort/OutPort，实现是 Wire。不保留历史，慢消费者可能跳帧
GlobalBus / GlobalMemory 用户写 GlobalBus*；init 里 CreateGlobalBus。有戳、查表
LocalBus / LocalMemory   用户写 LocalBus*；init 里 CreateLocalBus。当前槽、不查表
PrivateData              与某个 Process 一一对应的私有状态（只存在于设计）
```

```mermaid
flowchart LR
  subgraph application [Application]
    subgraph modA [ModuleA]
      ProcA[Process]
      LBA["LocalMemory"]
      PrivA[PrivateData设计态]
      ProcA -->|"参数"| ProcA2[下一 Process]
      LBA -.->|"CreateLocalBus"| ProcA
      ProcA -.-> LBA
      ProcA -.->|"不进存储不必实现类型"| PrivA
    end
    GB["GlobalMemory"]
    subgraph modB [ModuleB]
      ProcB[Process]
      LBB["LocalMemory"]
      PrivB[PrivateData设计态]
      LBB -.->|"CreateLocalBus"| ProcB
      ProcB -.-> LBB
      ProcB -.->|"不进存储不必实现类型"| PrivB
    end
    modA -->|"Port Wire"| modB
    GBus[GlobalBus]
    GBus -.-> GB
    modA -.-> GBus
    modB -.-> GBus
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

普通 Port 保留最新值，需要逐次确认时使用可靠交付端口。经 GlobalBus 读 GlobalMemory 时允许付出查时间的代价。不为了「设计模式」而设计模式。不为尚未出现的需求引入过度抽象。使用 C++20，初期不依赖 ROS、DDS 等大型通信框架。

## 初始化与运行

构造时登记组件和端口，初始化时绑定共享存储。运行时通过已确定的端口和总线访问数据，避免按名称查找 Topic。参见 [生命周期与线程](api/lifecycle.html)。
