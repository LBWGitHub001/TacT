# 封装

本文约束装配。公理见 [Axioms.md](Axioms.md)。分层见 [Architecture.md](Architecture.md)，端口与存储见 [Dataflow.md](Dataflow.md)，触发见 [Trigger.md](Trigger.md)，线程持有见 [Thread.md](Thread.md)。完整装配示例只在本文。

**装配单位都是组件。** App 是 `Plugin<Highest, layer::Application, enable_memory<Global>, enable_bus<Application, Global>, enable_wire>`，再**组合**下一层 Module 组件。每个 Module 构造收 `Parent &`。Stage 用 `parent()` 追溯。Process / `IAlgorithm` 仍可写：算法不绑 Bus。

构造：全部 Module `camera(*this)`。构造函数里 `this->GlobalAccess::CreateGlobalBus<Type, Topic>()` / `this->LocalAccess::CreateLocalBus`。Application 不罗列各份 GlobalMemory。用户不写 Memory 成员。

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
  class Stage {
    enable_bus Global
    enable_bus Local
    parent()
  }
  class Process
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
  Module --> Stage : compose
  Stage --> Process : compose
  Stage --> Module : module
  IAlgorithm <|-- Algorithm
  Process --> IAlgorithm : call
  Module --> GlobalBus : ref
  Module --> LocalBus : ref
  GlobalBus <|-- GlobalMemory
  LocalBus <|-- LocalMemory
  Process --> LocalBus : ref
```

## Application

进程里的装配根。类型上是带全局 Memory、GlobalBus 与接线表的组件，成员是下一层 Module / Param / Router / Device。不继承 Module。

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
- `Server` 是现成 Module：`RequestPort` + `ResponsePort`，用户只写 `serve`。`ParaServer` 是 Param 组件（不是 Module），管 YAML 参数，不是请求-应答
- `DataFanout` / `DataSelector` 是 Router 组件：端口分发 / 合并，不占线程
- `Device` 是自持线程源头：有 Port，无 Trigger；框架不 `spin`、不 join
- 各 Module / Param / Router / Device 构造都收 `*this`
- **不**手写 `connect()`：PortBank 按 Topic 把唯一 Out 与唯一 In 配成 Wire。派生 App 里 `static_assert(check_application<带 PortsTuple 的组件...>())`
- 一拍跑整棵树：`app.spin_once()`（按成员构造顺序调各子组件的 `spin_once` / `run`）。Stage 仍由用户 `run()` 内部调用
- 持续跑：`app.spin()` 给混了 `enable_thread` 的子 Module 各开一条框架线程；`app.request_stop()` 再返回。接续 Module、ParaServer、Router、Device 不开框架线程。Device 在自己的 `request_stop` 里 join 自持线程。见 [Thread.md](Thread.md)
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

一拍不必手写每个 `run()`：

```cpp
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

`Trig` 必须是四种触发器之一。跨 Module 的共享量是 `GlobalBus<Type, Topic> &` 成员；模块内是 `LocalBus<Type, Topic> &`。都不继承进业务类型，构造期 `this->GlobalAccess::CreateGlobalBus` / `this->LocalAccess::CreateLocalBus` 绑死。

Stage 也是成员。构造函数里 `detect(*this)`，Process 拿到 LocalBus 引用。Stage 不声明 Port。

```cpp
struct IAlgorithm {
  virtual DetectionList apply(const ImageFrame & image,
                              const Transform & tf,
                              const FsmState * fsm) = 0;
};

struct YoloDetect : IAlgorithm {
  DetectionList apply(const ImageFrame & image,
                      const Transform & tf,
                      const FsmState * fsm) override;
};

struct DetectProcess {
  LocalBus<FsmState, DetectFsm> & fsm;
  IAlgorithm & algo;
  DetectionList apply(const ImageFrame & image, const Transform & tf) {
    return algo.apply(image, tf, fsm.get());
  }
};

struct DetectStage : Stage<DetectorModule> {
  YoloDetect algo;
  DetectProcess process;
  explicit DetectStage(DetectorModule & m);
};

struct DetectorModule : Module<
    Application,
    InputTrigger<CamToDet>,
    InPort<ImageFrame, CamToDet>,
    OutPort<DetectionList, DetToAim>> {
  GlobalBus<Transform, GimbalFrame> & gimbal;
  LocalBus<FsmState, DetectFsm> & fsm;
  DetectStage detect;

  explicit DetectorModule(Application & app);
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

`host.CreateGlobalBus<Type, Topic>()` / `CreateLocalBus` 是构造期、按类型取引用，不是字符串哈希。沿 `parent()` 落到带对应 `enable_memory` 的组件。不能先默认构造再绑引用。`run` 无 Port 参数。

Camera / Recorder / Reset 无 Bus 成员，仍收父 App。信号触发时 `notify()` 就在 Module 上。

Module 的 `run` 经 GlobalBus `at(t)`，把值传给 Process；Process 从 LocalBus `get()` / `put()`，再调 `IAlgorithm`。算法不绑 Bus、不绑 Memory。

`DetectStage(DetectorModule & m)` 里把 LocalBus 交给 Process，把 `algo` 交给 Process。同一 Module 里多个 Stage 可各自拿同一份 Local 的引用。

### Stage

```cpp
template <typename Parent>
class Stage : public Plugin<Parent, layer::Stage,
                 enable_bus<Stage<Parent>, Global>,
                 enable_bus<Stage<Parent>, Local>> {
  explicit Stage(Parent & parent);
};
```

无 Port、无 Trigger、无自己的 Memory 能力。`stage.Create*Bus()` 经 `parent()` 走到父组件。

### Device

```cpp
template <typename Parent, typename... Ports>
class Device : public Plugin<Parent, layer::Device, enable_port<Ports...>> {
  explicit Device(Parent & parent);
};
```

有 Port，无 Trigger，无 `enable_thread`，无 Bus。`spin_once` / `spin` 保持默认空。内部线程里 `this->Port::send<Topic>()`。覆盖 `request_stop` 时先 `IPlugin::request_stop()`，再停 SDK 并 join。下游用 Module + `InputTrigger` 换手。见 [Axioms.md](Axioms.md)。

### 契约

0. **限定来源**：mixin 函数 **必须**写 `this->来源::函数`。`this->period()` / `this->send` 能找到，但必须标清来自哪条基类：`this->Trigger::period()`、`this->Port::get<Topic>()` / `this->Port::send<Topic>()`、`this->GlobalAccess::CreateGlobalBus<Type, Topic>()`、`this->LocalAccess::CreateLocalBus<Type, Topic>()`。类模板里基类嵌套名不可见，先 `using typename Base::Port`（以及 Trigger / GlobalAccess / LocalAccess）。
1. **端口**：基类列表 = 跨组件的 In/Out。同一 Topic 恰好一对：`check_application` 编译期校验，Module / Router / Device 构造时登记到本 App 的 PortBank。Stage 无 Port。见 Dataflow。
2. **`run`**：一拍入口（IPlugin 虚函数）。无 Port 参数。用户代码 **必须**写 `this->Port::get<Topic>()` / `this->Port::send<Topic>()`。`InputTrigger<Topic>` 听该 InPort，可另有只读 InPort。内部 Stage 由 `run` 顺序调用。`spin_once` 在 Application 上按子表递归，在 Module / Router 上等于 `run()`，Device 默认空。
3. **Trigger**：`enable_trigger<Module<...>, Trig>` 是组件能力。写在 `Module<Parent, Trig, Ports...>` 里并公开继承。没有 Trigger 成员。`wait` / `notify` / `period` **必须**写 `this->Trigger::`。见 Trigger.md。
4. **潜在线程**：自触发 / 输入 / 信号有 `idle / busy / shutdown`。框架线程看 `enable_thread`，见 [Thread.md](Thread.md)。`Application::spin()` 只给混了该能力的 Module 开线程；也可用 `TaskLoop`。接续 / Param / Router / Device 不开框架线程。
5. **Bus**：`CreateGlobalBus` / `CreateLocalBus` 是 `enable_bus` 成员，必须写 `this->GlobalAccess::` / `this->LocalAccess::`。Process 拿 LocalBus 引用。`gimbal.at(t)` 在 Module；`fsm.get()` 在 Process。
6. **Process / Algorithm**：Process 固定；算法由 `IAlgorithm` 派生、可替换。Stage 本身无虚基框架。算法不绑 Bus。

接续写在上游循环里（若该下游是接续而不是输入触发）：

```cpp
camera.run();
next.run();  // ContinuationTrigger：同线程阻塞
```
