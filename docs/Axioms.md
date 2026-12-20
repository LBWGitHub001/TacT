# 公理与定义

系统梳理从本文开始。什么是什么、什么允许、什么禁止，只在这里立。其它文档只讲机制，不另立一套定义。

- 六种层级的特点：[Layers.md](Layers.md)
- 分层、目录、能力包：[Architecture.md](Architecture.md)
- Port / Wire / Bus / Memory：[Dataflow.md](Dataflow.md)
- Module 上 `wait` → `run`：[Trigger.md](Trigger.md)
- 谁创建、谁 join 内核线程：[Thread.md](Thread.md)
- 怎么装进 Application：[Encapsulation.md](Encapsulation.md)
- 业务工程目录：[ProjectLayers.md](ProjectLayers.md)

## 公理

**A0. 装配单位都是组件。** 一切可被包含的对象都是 `IPlugin`，经 `Plugin<Parent, Layer, 能力...>` 打开能力。Port、Trigger、Memory、Bus、Wire、Highest 不是组件。

**A1. Module ⇔ 框架线程 ⇔ Trigger。** 三者同在或同不在。

- 有 Trigger，是因为 Module 持有一条**框架线程**：`wait` 把这条线程挂起，门铃 / `notify` 叫醒，再 `run` 一拍。
- 没有框架线程，就没有 Trigger。
- 只有 `layer::Module` 可混 `enable_trigger`、`enable_thread`。
- `Application::spin()` 只给 `owns_thread()` 为真的直接子组件开线程，并在停机后 join。那条线程就是该 Module 的框架线程。
- 每个 Module 都有框架线程。同线程上的后续计算是 Module 内的 Process，不是另一种 Trigger。

**A2. 框架线程与自持线程不是同一种东西。**

- **框架线程**：`enable_thread` 声明、`spin()` 创建、`request_stop` 叫醒 `wait`、`spin()` join。诊断 JSON `capabilities` 含 `"thread"`。
- **自持线程**：Device（或用户代码）自己 `std::thread` / SDK 回调。框架不创建、不调度、不 join。不混 `enable_thread`，JSON 不含 `"thread"`。
- 「只有 Module 可以持有线程」精确含义：**只有 Module 的线程由框架创建和 join。** Device 可以有线程，框架看不见。

**A3. 一个 Module 的 `run` / 端口，全局至多一条内核线程在碰。** 框架循环和自持不得叠在同一个 Module 上。Device 的内部循环只允许 `send`、写自己拿到的 Bus，或调自己的 `run()` 当一拍；禁止去调别的 Module 的 `run()`。

**A4. `run()` 永远是一拍。** 不循环、不 `wait`、不 `join`。循环在框架的 `spin()`（`wait` → `run`）或 Device 自己的内部线程里。

**A5. Port 按 Topic 1-1。** 同一 Application 内每个 Topic 恰好一对同种端口（`OutPort`/`InPort` 或 `ResponsePort`/`RequestPort`），Type 相同。一对多 / 多对一用 Router 做 `get` 再 `send`，不把一条 Wire 接到多个 In。Process 无 Port，不进这张表。

**A6. 无 Trigger 的组件，框架不驱动其持续运行。** Router / Initial / Device 的 `app.spin()` 都跳过。Router 要跑，必须由某条已存在的执行流同步调 `run()`。Device 要跑，靠自持线程。Initial 只在 `init()` 跑一次。Process 要跑，由父 `Module::run()` 同步调用。

## 定义：层级

链条：`Highest`（无实例）→ Application → Module | Device | Router | Initial。**Process 只挂 Module，与 Module 不平级。**

| 层级 | 是什么 |
|------|--------|
| Application | 链顶。Global Memory、GlobalBus、PortBank（`enable_wire`）。给子 Module 开框架线程。自己无 Trigger、无 `enable_thread`。 |
| Module | 有 Port、有 Trigger、有框架线程。可有 Local Memory 与两种 Bus。计算单元。入口 `run()`。 |
| Process | Module 里的一段过程。无 Port、无 Trigger、无 `enable_thread`。可用 Bus（沿 `parent()` 追溯）。由父 `run()` 同步调用。 |
| Algorithm | Process 的变体。模板参数列出端口类型，不接线、不进 PortBank。数据由父 Module `get`/`send` 或函数参数喂入。 |
| Initial | 一次性准备。无 Port、无 Trigger、无线程。只在 `init()` 跑一次。可 GlobalBus。`init_memory` 只能写在本类型上。 |
| Router | 端口合并 / 分发（DataFanout / DataSelector）。有 Port，无 Trigger，无线程。`spin_once()` = `run()`。持续跑须由 Module 同步调用。 |
| Device | 可有 Port（可空）、Local Memory 与两种 Bus。无 Trigger，无 `enable_thread`。框架不 `spin`、不 join。设备循环可 `send` / 写 Bus；`request_stop` 里用户停 SDK 并 join。`spin_once` 保持默认空。 |

## 定义：能力与执行

- **能力**：`enable_port` / `enable_trigger` / `enable_thread` / `enable_memory` / `enable_bus` / `enable_wire`。没打开的能力在该类型上不存在。
- **Trigger**：Module 框架线程的停车位，不是通用事件总线。三种契约：Self / Input / Signal（Timer 派生 Self）。
- **`enable_thread`**：声明「请 `spin()` 给我开一条内核线程」。不是「这个对象进程里存在某条线程」。
- **`init()` / `init_tree()`**：一次性准备。构造只登记与 `install_ports`。`app.init()` 串行走整树（先本节点 `init()` 再子组件），走完才允许 `run` / `spin` / `spin_once`。Create*Bus、参数初值、Device 自持线程都写在 `init()`。
- **`spin()`**：持续跑。App 上 = 给 `owns_thread` 子组件开线程；Module 上 = `wait` → `run` 直到 stop。
- **`spin_once()`**：一拍。App 按子表递归；Module / Router 等于 `run()`；Device / Initial / Process 默认空。
- **`request_stop()`**：置停、叫醒 `wait`、递归子组件。框架随后 join 的只是 `spin()` 开出来的线程。Device 必须在自己的 override 里 join 自持线程。

## 定义：数据

- **Port / Wire**：跨组件直连，1-1，无记忆。用户写 In/Out，实现是 Wire。只出现在 Application 的 Module / Router / Device 上。
- **GlobalBus / LocalBus**：有记忆的存储口。Create*Bus 写在 `init()`，按类型取指针或句柄。带初值的创建（`init_memory`）只能在 Initial 上。Module / Device / Process / Initial 按各自能力使用。
- **Topic**：编译期类型。C++20 规范写法是 `tact::Topic<"Name">`：字符串字面量做成类型，两端写同一个名字就是同一个 Topic。热路径按类型访问。示例与新代码都用字符串 Topic。
- **参数**：`Parameter` Module 维护的共享表。启动时把 YAML 展平成 `ParamTable`，整份配置只占一条 `GlobalBus<ParamTable, Topic<"ParamTopic">>`。表内键是点号路径字符串，例如 `source.amplitude`。`get(key)` 返回该键上变量的引用。

## 换手

Device 内部线程 `send` → Wire 门铃 → 下游 **Module + InputTrigger** 的 `wait` 醒来 → 框架线程 `run`。这是外星线程进入框架世界的唯一正规边界。

相机 ioctl 堵在 `run()` 里、由 `spin()` 开线程的，仍是 **Module + SelfTrigger**，不是 Device。

```mermaid
flowchart LR
  subgraph device [Device]
    SdkThread[self_held_thread]
    SdkThread -->|"send"| OutPort
  end
  subgraph module [Module]
    Wait[InputTrigger.wait]
    Run[run]
    Proc[Process]
    Wait --> Run
    Run --> Proc
  end
  OutPort -->|"Wire doorbell"| Wait
```

## 已知例外

- **`TaskLoop`**：与 `Module::spin()` 重复的第二种开线程 API。本轮不删。
- **`SelfTrigger` 的 `wait` 为空**：框架线程若 `run()` 不阻塞会空转。合法用法是 `run()` 内阻塞 IO，或改用 Device。

## 禁止

- Device / Router / Initial / Process / Application 混 `enable_thread` 或 `enable_trigger`。
- 未 `Application::init()` 就 `run` / `spin` / `spin_once`。
- Module / Device 上调用 `init_memory`（没有这个成员）。
- Process 混 Port（不接线、不进 PortBank）。Algorithm 的端口列表只是描述。
- 自持的设备循环调用其它 Module 的 `run()`。
- 把 Process 做成 Application 子组件，与 Module 平级。
