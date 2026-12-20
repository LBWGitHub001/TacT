# 数据流机制

本文约束三条数据路。公理见 [Axioms.md](Axioms.md)。分层见 [Architecture.md](Architecture.md)。触发见 [Trigger.md](Trigger.md)。Application / Module / Process / Device 装配见 [Encapsulation.md](Encapsulation.md)。线程持有见 [Thread.md](Thread.md)。

三条路：

- **直连**：用户写 `InPort` / `OutPort`（流水线）或 `RequestPort` / `ResponsePort`（可靠交付）。Application 按 Topic 接成 **Wire**（用户不写 Wire）。一条线 1-1。core 只有 `IPort`。
- **跨 Module 存储**：有 GlobalBus 能力的组件写 `GlobalBus<Type, Topic> *`。访问 App 的 `enable_memory<Global>`。`init()` 里 `host.CreateGlobalBus<Type, Topic>()`，Bank 懒创建 `GlobalMemory`。`GlobalMemory : GlobalBus`，同一对象。有记忆，查时间可能有损失。带初值只能用 Initial 的 `init_memory`。参数表也走这条路：`Parameter` 写入 `GlobalBus<ParamTable, Topic<"ParamTopic">>`，读者 `value().get("a.b")` 拿到该键上的引用。
- **模块内存储**：有 LocalBus 能力的组件写 `LocalBus<Type, Topic> *`。访问 Module 的 `enable_memory<Local>`。`init()` 里 `host.CreateLocalBus<Type, Topic>()`，Bank 懒创建 `LocalMemory`。`LocalMemory : LocalBus`。Local **也是 Bus**，作用域不同。

没有 GlobalBus 能力的组件不能碰 GlobalMemory。只有 Global 能力的 App 没有 `CreateLocalBus`。Module / Device 默认可两种 Bus。Process 之间没有 Port。

## 总图

实线是直连（Port，实现是 Wire），边上的名字是 Port 的 Topic。虚线是 GlobalBus，与 GlobalMemory 同一对象。一条实线只进一个下游，不在图上分叉。

```mermaid
flowchart TB
  GM["GlobalMemory GimbalFrame"]
  subgraph cam [CameraModule]
    CamRun[run]
  end
  subgraph rec [RecorderModule]
    RecRun[run]
  end
  subgraph det [DetectorModule]
    DetRun[run]
    DetProc[Process]
    DetBus["GlobalBus GimbalFrame"]
    LM["LocalMemory DetectFsm"]
    DetRun --> DetProc
    DetProc --> DetBus
    DetBus --- GM
    LM -.->|"CreateLocalBus"| DetProc
    DetProc -.-> LM
  end
  subgraph aim [AimModule]
    AimRun[run]
    AimProc[Process]
    AimBus["GlobalBus GimbalFrame"]
    AimRun --> AimProc
    AimProc --> AimBus
    AimBus --- GM
  end
  CamRun -->|"CamToDet"| DetRun
  CamRun -->|"CamToRec"| RecRun
  DetRun -->|"DetToAim"| AimRun
```

- 实线：相同 Topic 的一个 `OutPort<T, Topic>` 与一个 `InPort<T, Topic>` 配成 Wire（1-1）。`check_application` 编译期校验；运行时登记到该 Application 的 PortBank。用户不写 `connect()`、不写 Wire。
- 相机既给检测又给录制：两个 Topic（`CamToDet`、`CamToRec`），两次显式 `send`，不是一条线扇出。相机没有 GlobalBus，不写 GlobalMemory。
- 有 GlobalBus 能力的组件在 `init()` 里 `CREATE_GLOBAL_BUS(slot)`，指针绑到那份 GlobalMemory；带时间戳，读时查表。
- LocalBus：`init()` 里 `CREATE_LOCAL_BUS(slot)`；当前槽，不查时间。

## 通信方式 1：直连

顺序：**Port（Type + Topic）→ Module 的 enable_port → 无参 run → 登记到本 App 的 PortBank 配成 Wire**。

### IPort

直连边的设计基类。与 IMemory **不互相继承**。热路径 **无虚函数**：`Type` / `Topic` 编译期钉死。

不存历史、不进 GlobalMemory / LocalMemory、不查时间、没有 RingBuffer。也没有 `put(t)` / `at(t)`。`IPort` 本身无槽。槽在现成 `OutPort` / `ResponsePort` 上；配对后入端指向同一槽，那条实现边叫 Wire。

- `Type`：线上走的载荷（`ImageFrame`、`DetectionList`）。
- `Topic`：这条 1-1 线是谁连谁（`CamToDet`）。不是 GlobalBus / LocalBus 上的 Topic，也不是 ROS 那种可多订的名字。规范写法是 `tact::Topic<"CamToDet">`。

```cpp
using CamToDet = tact::Topic<"CamToDet">;
using CamToRec = tact::Topic<"CamToRec">;
using DetToAim = tact::Topic<"DetToAim">;

template <typename Type, typename Topic>
class IPort {
  using Payload = Type;
  using TopicTag = Topic;
};

template <typename Type, typename Topic>
class InPort : public IPort<Type, Topic> {
  const Type * get() const;          // 拷句柄，不 ack
  DataHandle<Type> handle() const;   // 转发请 send(handle)
};

template <typename Type, typename Topic>
class OutPort : public IPort<Type, Topic> {
  void send(Type && value);                 // move 进槽，不拷 T
  void send(DataHandle<Type> handle);       // 只共享句柄
  [[deprecated]] void send(const Type &);   // 拷 T，强制 warning
};

template <typename Type, typename Topic>
class RequestPort : public IPort<Type, Topic> {
  const Type * take();               // 拷句柄并 ack
};

template <typename Type, typename Topic>
class ResponsePort : public IPort<Type, Topic> {
  void deliver(Type && value);              // move 进槽，等到 take
  void deliver(DataHandle<Type> handle);    // 只移交句柄
  [[deprecated]] void deliver(const Type &);
};
```

`bind` / `attach` / `wait_until` / `stop_wait` 是接线与门铃实现，不是用户 API。用户等输入用 Module 继承来的 `wait()`。

| 方法 | 在谁身上 | 做什么 |
|------|----------|--------|
| `get()` | InPort | 读当前句柄，空则尚未到达；不 ack |
| `handle()` | InPort | 当前槽的 `DataHandle`；转发请 `send(handle)`，不要 `send(*get())` |
| `send(T&&)` / `send(DataHandle)` | OutPort | 覆盖写入、`generation++`、叫醒等待的 In；不拷 `T` |
| `send(const T&)` | OutPort | 拷 `T` 进槽，并打 `deprecated` warning |
| `take()` | RequestPort | 读当前句柄并确认交付 |
| `deliver(T&&)` / `deliver(DataHandle)` | ResponsePort | 写入后堵住，直到对端 `take`；不拷 `T` |
| `get<Topic>()` / `send<Topic>()` / `handle<Topic>()` | enable_port | 流水线 |
| `take<Topic>()` / `deliver<Topic>()` | enable_port | 可靠交付 |
| `input_generation()` | 带 DriveTopic 的 Module | DriveTopic 对应入端的代数 |
| `wait()` | `InputTrigger<Topic>` 模块 | 听该 Topic 入端门铃 |

同一 `Topic` 必须恰好一对，且两端同种：`OutPort` 配 `InPort`，或 `ResponsePort` 配 `RequestPort`。`T` 相同。派生 App 里 `static_assert(check_application<带 PortsTuple 的组件...>())`。一对多 / 多对一不允许。两个 Application 实例各有一份 PortBank，Topic 互不抢。

用户 **无** `connect()`。Module 构造后把端口登记到本 Application 的 PortBank；两端齐了就把 In 接到唯一 Out 的槽（Wire）。不是进程级扫描。

`run` 无 Port 参数。`get<Topic>()` / `send<Topic>(value)` 来自 `enable_port`。多个 Out 各写各的 Topic。漏写某一端就是漏线，不隐式扇出。

拷贝不要和「无损失」混为一谈：

| 对象 | 规则 |
|------|------|
| 类内成员（Port 两端持有的句柄、可复用缓冲） | 零拷贝，只移交或共享所有权 |
| 临时量（栈上局部对象、当帧算完即丢的中间值） | 只应 `std::move` 进 `send(T&&)`；move 进槽一次后只交 `DataHandle` |
| 转发 / 一对多 | `send(handle)`；`DataFanout` / `DataSelector` 共享同一句柄，不拷 `T` |
| 左值 `send(x)` / `send(*ptr)` | 仍能编译，但会拷 `T`，并强制 `deprecated` warning |

无损失指的是 Wire：没有记忆、没有查时间、没有换成另一份数据。热路径 `send(std::move(x))` 或 `send(handle)` 不拷 `T`。

```mermaid
classDiagram
  class IPort {
    Type
    Topic
    slot handle
    generation
  }
  class InPort {
    get()
    generation()
  }
  class OutPort {
    send()
  }
  IPort <|-- InPort
  IPort <|-- OutPort
  class enable_port {
    send_Topic()
    get_Topic()
    input_generation()
  }
  class Module {
    run()
  }
  InPort <|-- enable_port
  OutPort <|-- enable_port
  enable_port <|-- Module
```

### Module 继承端口

Module 经 `enable_port<Ports...>` **公开继承** 端口列表，不是成员里再放一层包装，也不是 Port 的子类反过来当 Module。

```cpp
template <typename Parent, typename Trig, typename... Ports>
class Module : public Plugin<Parent, layer::Module,
                 enable_trigger<Module<...>, Trig>,
                 enable_port<Ports...>,
                 enable_memory<Local>,
                 enable_bus<Module<...>, Global>,
                 enable_bus<Module<...>, Local>> {};
```

跨 Module 的端口只出现在这个基类列表和 `enable_port` 的 `get` / `send` 上。Process **没有** Port。Trigger 是模板参数。`Create*Bus` 是 `enable_bus` 的成员。装配见 [Encapsulation.md](Encapsulation.md)。

### run

`run` 是 Module 的入口。Trigger 等到条件满足后调用它。

- **参数**：无。继承端口上的 `this->Port::get<Topic>()` / `this->Port::send<Topic>()` 来自 `enable_port`。没有 InPort = 自触发源。用户 `run()` **必须**写 `this->Port::`，不要只写 `this->get` / `this->send`。
- **返回值**：`void`。用 `this->Port::send<Topic>` 显式发送。可发多个 Out，各写各的 Topic。漏写某一端就是漏线，不隐式扇出。

```cpp
struct CameraModule : Module<
    Application,
    SelfTrigger,
    OutPort<ImageFrame, CamToDet>,
    OutPort<ImageFrame, CamToRec>> {
  void run() override;
};

struct RecorderModule : Module<Application, InputTrigger<CamToRec>, InPort<ImageFrame, CamToRec>> {
  void run() override;
};
```

带 Bus、Process、Algorithm 的 Detector 只写在 [Encapsulation.md](Encapsulation.md)。

`run` 可以 `this->Port::get<Topic>()` 已声明的 InPort。门铃只听 `InputTrigger<Topic>` 点名的那一个；其它 InPort 只作槽读取。见 [Trigger.md](Trigger.md)。不该挡住这一拍的共享量不要做成 InPort：有 GlobalBus 则在 `run` / Process 里 `at(t)`；LocalBus 在 Process 里 `get()`。

```mermaid
sequenceDiagram
  participant Trig as Trigger
  participant RunFn as run
  participant Out as OutPort
  participant In as InPort
  Trig->>RunFn: 触发成立立刻 run
  RunFn->>Out: send Topic
  Out->>In: Wire 同一句柄
  Note over In: get 读当前值
```

### 接线（Wire）

用户不写 `connect()`，也不声明 `Wire`。Application 持有全部带 Port 的子组件，并打开 `enable_wire`（本实例一份 PortBank）。`check_application<带 PortsTuple 的组件...>()` 编译期从类型列表收齐端口、校验 Topic 1-1 且 Type 相同；须在派生 App 里 `static_assert`。C++20 不能反射成员，无法把组件列表塞进 `Application<>` 模板参数。

运行时：Module / Router / Device 构造在 `parent_` 就绪后把 In/Out 登记到**该 Application** 的 PortBank。两端齐了就接上。根在 Application，不是进程级静态表。Port 不走构造参数。裸 `InPort`/`OutPort`（不经 Module / Router / Device）不接线。

一对多 / 多对一不能在 Wire 层做（破坏 1-1）。现成 Router：`DataFanout` 对所有（或 mask 选中的）Out `send` 同一句柄（共享一份 `T`）；`DataSelector` 按控制口 `index` 取一路 `handle` 再 `send` 到 Out。控制线小结构体仍走 `send(T&&)`。控制线也是普通 1-1 Port。Router 不占线程，见 [Thread.md](Thread.md)。

Bus 是另一条路：有对应 `enable_bus` 的组件在 `init()` 里 `CREATE_GLOBAL_BUS(slot)` / `CREATE_LOCAL_BUS(slot)`，见下。Application 不替 Module 罗列各份 GlobalMemory。

## 通信方式 2：跨 Module 存储

**GlobalBus 之于 GlobalMemory，如 Port 之于 Wire。** 用户在组件上写 GlobalBus；App 的 `enable_memory<Global>` 持有 GlobalMemory；二者同一对象。读存储不是在走管线，也不触发 `run`。

不是一个袋子里塞很多量，而是 **每一份** 共享量一个 `GlobalMemory<Type, Topic>` 实例，第一次申请时创建。Port 的 Topic（`CamToDet`）和 Bus 的 Topic（`GimbalFrame`）不是同一种标签。

### GlobalBus

组件上的访问口。**不继承**进业务类型。成员是引用，构造时一次绑死。每个 Module 仍收 `Parent &` 以形成组件链。

```cpp
template <typename Type, typename Topic>
class GlobalBus : public IMemory<Type, Topic> {
  void put(Timestamp t, DataHandle<Type> h);
  std::optional<DataHandle<Type>> at(Timestamp t) const;
};
```

调用仍是 `gimbal.at(t)`。有 GlobalBus 的组件里不写 GlobalMemory 类型。槽不在访问口上，在 `GlobalMemory` 里。

### IMemory

存储设计基类。与 IPort **不互相继承**。热路径 **无虚函数**。用户在 Module 上不写 `IMemory`。

```cpp
template <typename Type, typename Topic>
class IMemory {
  // 设计基类。Buffer 在 GlobalMemory / LocalMemory 里
};

using GimbalFrame = tact::Topic<"GimbalFrame">;    // GlobalBus：坐标系
using ChassisState = tact::Topic<"ChassisState">;  // GlobalBus：底盘状态
using DetectFsm = tact::Topic<"DetectFsm">;        // LocalBus：检测状态机
```

Topic 是编译期类型。推荐直接写 `tact::Topic<"Name">`，不必再为每个 Topic 建空结构体。同一种 `Type`、两份存储，必须是两个 Topic、两个实例。热路径不按字符串查找。

### 所有权与构造

`init()` 里 `CREATE_GLOBAL_BUS(slot)` / `CREATE_LOCAL_BUS(slot)` 按成员类型推导 Type+Topic，绑到指针或默认可空的句柄。不是 `connect()`，热路径不查找。本层须有对应 `enable_bus` 成员，否则编译失败。

- **GlobalMemory**：落在带 `enable_memory<Global>` 的 App 层 Bank。继承 GlobalBus，故 `CreateGlobalBus` 返回 `GlobalBus<Type, Topic> &`，即那份对象。
- **LocalMemory**：落在带 `enable_memory<Local>` 的 Module 层 Bank。继承 LocalBus。探测顺序：本层 `memory` / `local`，否则 `parent()`。

Application 组合各 Module。有 GlobalBus 的才 `detector(*this)`。完整构造见 [Encapsulation.md](Encapsulation.md)。

```mermaid
classDiagram
  class GlobalBus {
    put_t_handle
    at_t
  }
  class LocalBus {
    put_handle
    get()
  }
  class IMemory {
    Type
    Topic
  }
  class GlobalMemory {
    samples
  }
  class LocalMemory {
    handle
  }
  IMemory <|-- GlobalBus
  IMemory <|-- LocalBus
  GlobalBus <|-- GlobalMemory
  LocalBus <|-- LocalMemory
  Module --> GlobalBus : ref
  Module --> LocalBus : ref
  Process --> LocalBus : ref
```

### GlobalMemory

```cpp
template <typename Type, typename Topic>
class GlobalMemory : public GlobalBus<Type, Topic> {
  explicit GlobalMemory(std::size_t capacity);
};
```

进程内共享。每一份实例：自己的时间表 Buffer + 一把短锁。内部可用 Channel / RingBuffer，**用户 API 不出现 Channel**。容量 1 = 只留最新。`put` / `at` 就是 GlobalBus 上的方法，没有第二份对象。用户不写这个类型。

| 方法 | 做什么 |
|------|--------|
| 构造 `capacity` | 分配这一份时间表（Bank 第一次申请时） |
| `put(t, value)` / `put(t, h)` | 写入。`t` 必须非递减，否则拒绝、不写环 |
| `at(t)` | **精确匹配** `t`。没有相等样本返回空（查时间损失） |

邻近 / 夹逼不在本期。锁在 `put` / `at` 内，拷完句柄再释放。谁 `put` 由带该 GlobalBus 的组件负责。

```cpp
gimbal.put(t, pose);
auto tf = gimbal.at(t);  // 可能空
```

```mermaid
sequenceDiagram
  participant RunFn as run
  participant B as GlobalBus_same_as_GlobalMemory
  RunFn->>B: put t handle
  Note over B: 写入这一份时间表
  RunFn->>B: at t
  B-->>RunFn: handle 或 miss
```

## 通信方式 3：模块内存储

### LocalBus / LocalMemory

Local **也是 Bus**。访问口是 `LocalBus`；槽在 `LocalMemory` 里，二者同一对象。

```cpp
template <typename Type, typename Topic>
class LocalBus : public IMemory<Type, Topic> {
  void put(Type value);           // 常用：直接写值
  void put(DataHandle<Type> h);   // 空句柄清空；已有句柄零拷贝
  const Type * get() const;
};

template <typename Type, typename Topic>
class LocalMemory : public LocalBus<Type, Topic> {};
```

本 Module 线程内。每一份实例一个当前槽。无历史、无时间戳、无锁。第一次 `CreateLocalBus` 即就绪。Process 调 `get()` / `put()`，不拥有这份存储。

| 方法 | 做什么 |
|------|--------|
| `put(value)` | 覆盖当前槽 |
| `put(h)` | 覆盖当前句柄；空句柄清空 |
| `get()` | 读当前值指针；未 put 过为空 |
| `value()` | 读 `const Type &`；未 put 过抛异常 |
| `get_or(x)` | 有值则拷贝，否则返回 `x` |

```cpp
fsm.put(next);
const FsmState *s = fsm.get();
```

**PrivateData 不是 LocalMemory。** 它只属于某一个 Process，别的 Process 看不见。只出现在设计里，框架不实现该类型。写代码时就是 Process 的成员。函数临时量既不进存储，也不叫 PrivateData；进 Port 时应 `std::move`，不要靠拷贝。

## 对照

| | 直连 | 跨 Module 存储 | 模块内存储 |
|--|------|----------------|------------|
| 用户看见 | Port（`InPort` / `OutPort`） | `GlobalBus<Type, Topic> *` | `LocalBus<Type, Topic> *` |
| 实现 | Wire | GlobalMemory（与 GlobalBus 同一对象） | LocalMemory（与 LocalBus 同一对象） |
| 硬件类比 | wire | 带时间的寄存器文件 | 当前值寄存器 |
| 基类 | IPort | IMemory；GlobalBus 是访问口 | IMemory；LocalBus 是访问口 |
| 能力 | `enable_port` + App 的 `enable_wire` | `enable_bus` 的 `CreateGlobalBus` → `enable_memory<Global>` | `enable_bus` 的 `CreateLocalBus` → `enable_memory<Local>` |
| 标识符 | Topic（谁连谁，如 CamToDet） | Topic（哪一份量，如 GimbalFrame） | Topic（如 DetectFsm） |
| 载体 | Module 公开继承端口；App 的 PortBank 构造期登记 | App 的 Bank 懒创建；`CreateGlobalBus` | Module 的 Bank 懒创建；`CreateLocalBus` |
| 方法 | `get<Topic>` / `send<Topic>` / `wait()` | `put(t,h)` / `at(t)` | `put(h)` / `get()` |
| 入口 | 无参 `run`；`get` / `send<Topic>` | Module / Process 经 GlobalBus | Process 对该实例 |
| 记忆 | 无。边不保存，只传递 | 有，按时间 | 有，当前一份 |
| 连谁 | 恰好一个上游、一个下游 | 多方各持 GlobalBus& 读同一对象 | 模块内各 Process 读同一实例 |
| 时间 | 不查 | 必须有戳、精确匹配 | 可无戳、不查表 |
| 损失 | 无损失：交到的就是发出的那份 | miss 即为查时间损失 | 无查时间损失 |
| 拓扑 | 只有 1-1；两路下游 = 两个 Topic + 两次 send | 一份对象一张表 | 一份实例一个槽 |
| 触发 | 见 Trigger.md | 不触发管线 | 不触发管线 |
| 例子 | 图像、检测 | 坐标系、底盘状态 | 状态机 |
