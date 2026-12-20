# 封装

本文约束装配。公理见 [Axioms.md](Axioms.md)。层级特点见 [Layers.md](Layers.md)。分层见 [Architecture.md](Architecture.md)，端口与存储见 [Dataflow.md](Dataflow.md)，触发见 [Trigger.md](Trigger.md)，线程持有见 [Thread.md](Thread.md)。完整装配示例只在本文。

**装配单位都是组件。** App 是 `Plugin<Highest, layer::Application, enable_memory<Global>, enable_bus<Application, Global>, enable_wire>`，再**组合**下一层 Module 组件。每个 Module 构造收 `Parent &`。Process 只挂 Module，用 `parent()` 追溯。Algorithm 是 Process 的变体：模板列出端口，不接线。`IAlgorithm` 仍可写：算法不绑 Bus。

构造：全部 Module `camera(*this)`，只登记与 `install_ports`。`init()` 里 `CREATE_GLOBAL_BUS(slot)` / `CREATE_LOCAL_BUS(slot)`，绑到指针或默认可空的句柄。必须 `app.init()` 之后才 `run` / `spin`。Application 不罗列各份 GlobalMemory。用户不写 Memory 成员。

```mermaid
classDiagram
  class Application {
    enable_memory Global
    enable_bus Global
    enable_wire
    compose modules
  }
  class Module {
    enable_port
    enable_trigger
    enable_thread
    enable_memory Local
    enable_bus Global
    enable_bus Local
    run()
  }
  class Process {
    enable_bus Global
    enable_bus Local
    parent()
  }
  class Algorithm
  class IAlgorithm
  class Trigger
  class InPort
  class OutPort
  class GlobalBus
  class LocalBus
  class GlobalMemory
  class LocalMemory
  Application --> Module : compose
  Application --> GlobalMemory : Bank lazy
  Application ..> Module : ctor if GlobalBus
  Trigger <|-- Module
  InPort <|-- Module
  OutPort <|-- Module
  Module --> LocalMemory : Bank lazy
  Module --> Process : compose
  Process --> Module : parent
  Process <|-- Algorithm
  IAlgorithm <|-- Algorithm
  Process --> IAlgorithm : call
  Module --> GlobalBus : ref
  Module --> LocalBus : ref
  GlobalBus <|-- GlobalMemory
  LocalBus <|-- LocalMemory
  Process --> LocalBus : ref
```

## Application

进程里的装配根。类型上是带全局 Memory、GlobalBus 与接线表的组件，成员是下一层 Module / Device / Router / Initial。不继承 Module。

```cpp
template <typename... Extra>
class Application : public Plugin<Highest, layer::Application,
                                  enable_memory<Global>,
                                  enable_bus<Application<Extra...>, Global>,
                                  enable_wire,
                                  Extra...> {};
```

职责：

- 打开 `enable_memory<Global>`：第一次 `CreateGlobalBus` 时 Bank 懒创建槽（坐标系、底盘状态等，一份量一个实例）
- 打开 `enable_wire`（`tact/port/`）：本实例一份 PortBank，带 Port 的子组件构造时把端口登记进来
- `Server` 是现成 Module：`RequestPort` + `ResponsePort`，用户只写 `serve`。`Parameter` 是现成 Module：启动时把 YAML 装进一张 `ParamTable`，运行期按键改值
- `DataFanout` / `DataSelector` 是 Router 组件：端口分发 / 合并，不占线程
- `Device` 有 Port、Bus、Memory，无 Trigger；框架不 `spin`、不 join
- 各 Module / Initial / Router / Device 构造都收 `*this`
- **不**手写 `connect()`：PortBank 按 Topic 把唯一 Out 与唯一 In 配成 Wire。派生 App 里 `static_assert(check_application<带 PortsTuple 的组件...>())`
- 一拍跑整棵树：`app.spin_once()`（按成员构造顺序调各子组件的 `spin_once` / `run`）。Process 仍由用户在父 `run()` 内部调用
- 一次性准备：`app.init()` 串行走整树。Create*Bus、`init_memory`、Device 自持线程都写在各节点 `init()`。未 init 禁止 `run` / `spin` / `spin_once`
- 持续跑：`app.spin()` 给混了 `enable_thread` 的子 Module 各开一条框架线程；`app.request_stop()` 再返回。Initial、Router、Device、Process 不开框架线程。Device 在自己的 `request_stop` 里 join 自持线程。见 [Thread.md](Thread.md)
- 仍可用 `TaskLoop`：输入 / 信号 `wait` 再 `run`。自触发不要套 TaskLoop（wait 为空会空转）
- 信号：持有目标 Module 引用后调继承来的 `notify()`
- 诊断：`app.struct_info()` 可读树；`app.struct_symbol()` 为 mangled 名；`app.struct_for_view()` 为带 `id` 的 JSON（能力含 `thread`、Port、Bus、Memory，链顶 `links`）。默认构建经 `tact/tools/view_struct.py` 写到 `build/struct/`。`info()` 已弃用。子组件表、接线登记不是用户 API。`owns_thread()` 由是否混 `enable_thread` 决定，诊断可见，用户不调用

```cpp
struct Application : tact::Application<> {
  CameraModule camera;
  DetectorModule detector;
  RecorderModule recorder;
  Application();
};

static_assert(
  tact::check_application<CameraModule, DetectorModule, RecorderModule>(),
  "端口必须 1-1");
```

Port 的 Wire 不走构造参数，也不走进程级表。用户不写 `GlobalMemory gimbal{16}`，不写 `PortBank`。

一拍不必手写每个 `run()`。必须先 `init()`：

```cpp
app.init();
app.spin_once();
```

有独立线程的循环（输入 / 信号）用 `TaskLoop`，对 Module 调继承来的 `wait()`，不要另放一个 Trigger 成员：

```cpp
TaskLoop<DetectorModule> loop(detector);
loop.start();
loop.request_stop();
loop.join();
```

## Module

封装单位。模板第一参数是 Parent，然后 Trigger 与端口：

```cpp
template <typename Parent, typename Trig, typename... Ports>
class Module : public Plugin<Parent, layer::Module,
                 enable_trigger<Module<...>, Trig>,
                 enable_port<Ports...>,
                 enable_memory<Local>,
                 enable_bus<Module<...>, Global>,
                 enable_bus<Module<...>, Local>> {};
```

`Trig` 必须是三种触发器之一。跨 Module 的共享量是 `GlobalBus<Type, Topic> *` 成员；模块内是 `LocalBus<Type, Topic> *`。都不继承进业务类型，`init()` 里 `CREATE_GLOBAL_BUS(slot)` / `CREATE_LOCAL_BUS(slot)` 绑死。

Process 也是成员。构造函数里 `detect(*this)`，Process 拿到 LocalBus 引用。Process 不声明 Port、不接线。

```cpp
struct IAlgorithm {
  virtual DetectionList apply(const ImageFrame & image,
                              const Transform & tf,
                              const FsmState * fsm) = 0;
};

struct YoloDetect : Algorithm<
                      DetectorModule,
                      InPort<ImageFrame, CamToDet>,
                      OutPort<DetectionList, DetToAim>>,
                    IAlgorithm {
  DetectionList apply(const ImageFrame & image,
                      const Transform & tf,
                      const FsmState * fsm) override;
};

struct DetectWork {
  LocalBus<FsmState, DetectFsm> * fsm = nullptr;
  IAlgorithm & algo;
  DetectionList apply(const ImageFrame & image, const Transform & tf) {
    return algo.apply(image, tf, fsm->get());
  }
};

struct Detect : Process<DetectorModule> {
  YoloDetect algo;
  DetectWork process;
  explicit Detect(DetectorModule & m);
};

struct DetectorModule : Module<
    Application,
    InputTrigger<CamToDet>,
    InPort<ImageFrame, CamToDet>,
    OutPort<DetectionList, DetToAim>> {
  GlobalBus<Transform, GimbalFrame> * gimbal = nullptr;
  LocalBus<FsmState, DetectFsm> * fsm = nullptr;
  Detect detect;

  explicit DetectorModule(Application & app);
  void init() override;
  void run() override;
};

struct CameraModule : Module<
    Application,
    SelfTrigger,
    OutPort<ImageFrame, CamToDet>,
    OutPort<ImageFrame, CamToRec>> {
  explicit CameraModule(Application & parent);
  void run() override;
};

struct RecorderModule : Module<
    Application,
    InputTrigger<CamToRec>,
    InPort<ImageFrame, CamToRec>> {
  explicit RecorderModule(Application & parent);
  void run() override;
};

struct ResetModule : Module<Application, SignalTrigger> {
  explicit ResetModule(Application & parent);
  void run() override;
};
```

`CREATE_GLOBAL_BUS(slot)` / `CREATE_LOCAL_BUS(slot)` 写在 `init()`，按成员类型推导绑到指针，不是字符串哈希。沿 `parent()` 落到带对应 `enable_memory` 的组件。`ReadOnly` 可默认构造，init 里赋值。`run` 无 Port 参数。必须先 `app.init()`。

Camera / Recorder / Reset 无 Bus 成员，仍收父 App。信号触发时 `notify()` 就在 Module 上。

Module 的 `run` 经 GlobalBus `at(t)`，把值传给 Process；Process 从 LocalBus `get()` / `put()`，再调 `IAlgorithm`。算法不绑 Bus、不绑 Memory。

`Detect(DetectorModule & m)` 里把 LocalBus 交给 DetectWork，把 `algo` 交给 DetectWork。同一 Module 里多个 Process 可各自拿同一份 Local 的引用。

### Process / Algorithm

```cpp
template <typename Parent>
class Process : public Plugin<Parent, layer::Process,
                 enable_bus<Process<Parent>, Global>,
                 enable_bus<Process<Parent>, Local>> {
  explicit Process(Parent & parent);
};

template <typename Parent, typename... Ports>
class Algorithm : public Process<Parent> {
  using DescribedPorts = std::tuple<Ports...>;
};
```

无 Port、无 Trigger、无 `enable_thread`、无自己的 Memory 能力。`process.Create*Bus()` 经 `parent()` 走到父组件。Algorithm 的 `Ports` 只 `static_assert` 是端口类型，不 `enable_port`、不进 PortBank。

### Device

```cpp
template <typename Parent, typename... Ports>
class Device : public Plugin<Parent, layer::Device,
                             enable_port<Ports...>,
                             enable_memory<Local>,
                             enable_bus<Device<...>, Global>,
                             enable_bus<Device<...>, Local>> {
  explicit Device(Parent & parent);
};
```

Port（可空）、Local Memory、两种 Bus。无 Trigger，无 `enable_thread`。`spin_once` / `spin` 保持默认空。`init()` 里 `Create*Bus` 与 Module 相同。设备循环里 `this->Port::send<Topic>()`，也可写 Bus。覆盖 `request_stop` 时先 `IPlugin::request_stop()`，再停 SDK 并 join。下游用 Module + `InputTrigger` 换手。见 [Axioms.md](Axioms.md)、[Layers.md](Layers.md)。

### Initial

```cpp
template <typename Parent>
class Initial : public Plugin<Parent, layer::Initial, enable_bus<Initial<Parent>, Global>> {
  template <typename Type, typename Topic>
  GlobalBus<Type, Topic> & init_memory(Type value);
};
```

无 Port、无 Trigger、无线程。只挂 Application，只在 `init()` 跑一次。`init_memory` 建槽并 `put(Timestamp{0}, value)`。

`Parameter` 是 Module：`init()` 读 YAML，展平为 `ParamTable`，写入 `GlobalBus<ParamTable, tact::Topic<"ParamTopic">>`。消费者在自己的 `init()` 里绑 `ReadOnly`，再 `get("a.b")` 得到 `const tact::ParameterValue &` 并保存；`run()` 用 `std::get<T>` 取出具体类型。非 const 的 `ParamTable` 上，`get` 返回可写引用，外界可以改这个变量。`set` 改已有键并增加代数。YAML 增键不必改 Topic 或结构体声明。

### 契约

0. **限定来源**：mixin 函数 **必须**写 `this->来源::函数`。`this->period()` / `this->send` 能找到，但必须标清来自哪条基类：`this->Trigger::period()`、`this->Port::get<Topic>()` / `this->Port::send<Topic>()`。Bus 绑定用 `CREATE_GLOBAL_BUS(slot)` / `CREATE_LOCAL_BUS(slot)`（展开为 `this->GlobalAccess::bind` / `this->LocalAccess::bind`），或仍写 `this->GlobalAccess::CreateGlobalBus<Type, Topic>()`。类模板里基类嵌套名不可见，先 `using typename Base::Port`（以及 Trigger / GlobalAccess / LocalAccess）。
1. **端口**：基类列表 = 跨组件的 In/Out。同一 Topic 恰好一对：`check_application` 编译期校验，Module / Router / Device 构造时登记到本 App 的 PortBank。Process 无 Port。见 Dataflow。
2. **`run`**：一拍入口（IPlugin 虚函数）。无 Port 参数。用户代码 **必须**写 `this->Port::get<Topic>()` / `this->Port::send<Topic>()`。`InputTrigger<Topic>` 听该 InPort，可另有只读 InPort。内部 Process 由父 `run` 顺序调用。`spin_once` 在 Application 上按子表递归，在 Module / Router 上等于 `run()`，Device / Process 默认空。
3. **Trigger**：`enable_trigger<Module<...>, Trig>` 是组件能力。写在 `Module<Parent, Trig, Ports...>` 里并公开继承。没有 Trigger 成员。`wait` / `notify` / `period` **必须**写 `this->Trigger::`。见 Trigger.md。
4. **潜在线程**：自触发 / 输入 / 信号有 `idle / busy / shutdown`。框架线程看 `enable_thread`，见 [Thread.md](Thread.md)。`Application::spin()` 只给混了该能力的 Module 开线程；也可用 `TaskLoop`。Initial / Router / Device / Process 不开框架线程。
5. **Bus**：`init()` 里 `CREATE_GLOBAL_BUS(slot)` / `CREATE_LOCAL_BUS(slot)`（`bind` 按成员类型推导）。仍可写 `this->GlobalAccess::CreateGlobalBus`。Process 拿 LocalBus 指针。热路径 `gimbal->at(t)` 在 Module；`fsm->get()` 在 Process。带初值只能 Initial::`init_memory`。
6. **Process / Algorithm**：Process 是 Module 内一段过程。Algorithm 用模板描述端口，不接线。可替换算法仍可由 `IAlgorithm` 派生。算法不绑 Bus。
