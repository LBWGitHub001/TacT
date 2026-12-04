# 触发机制

本文约束何时调用 Module 的 `run`。公理见 [Axioms.md](Axioms.md)。分层见 [Architecture.md](Architecture.md)，数据走 Port / Wire、GlobalBus / LocalBus 见 [Dataflow.md](Dataflow.md)，封装见 [Encapsulation.md](Encapsulation.md)，谁持有内核线程见 [Thread.md](Thread.md)。

Trigger 是 **Module 框架线程的停车位**：`wait` 挂起这条线程，门铃 / `notify` 叫醒，再 `run` 一拍。不运数据：图像、检测走 Port；坐标系经 GlobalBus；状态机走 LocalBus。只有 Module 可混 `enable_trigger`。Router / Param / Device 无 Trigger。框架是否开线程看 `enable_thread`，见 [Thread.md](Thread.md)。

`enable_trigger` 是组件能力。与 IPort / IMemory 同一口径：设计基类，热路径 **无虚函数**。Module 经 `enable_trigger<Module<...>, Trig>` **公开继承**一个 Trigger（`Module<Parent, Trig, Ports...>`）。一个 Module 只选一种。`wait` / `notify` / `request_stop` 在 Module 上，不是另有一个 Trigger 成员。见 [Encapsulation.md](Encapsulation.md)。

入口函数叫 **`run`**，不叫 `main`。无 InPort 参数；读输入用继承端口上的 `get<Topic>()`。

## 潜在线程与状态机

每个 Module 的 **Task**（`run` 所在的执行流）有 idle / busy / shutdown 状态。框架线程只看 `enable_thread`，见 [Thread.md](Thread.md)。

- 默认 Module（自触发 / 输入 / 信号）混了 `enable_thread`：`Application::spin()` 开一条会等待的内核线程。
- **接续不占新线程**：不混 `enable_thread`；在上游线程里直接、阻塞地调用后一个 `run`（已知例外，见 [Axioms.md](Axioms.md)）。
- Router / ParaServer / Device 无 Trigger，也无 `enable_thread`。Device 的持续运行靠自持线程。

触发一旦成立，**立刻**进入 `run`，不等调度器排队。不要做成 ROS executor，不要按名字注册 callback。

线程状态：

| 状态 | 含义 |
|------|------|
| idle | 在 Trigger 上等待 |
| busy | 正在执行 `run`（接续时还包括阻塞跑下游 Task） |
| shutdown | 正在/已经停，不再接触发 |

自触发 Module 的框架 `wait()` 为空，`run()` 必须自己阻塞（ioctl 等）；否则 `spin()` 空转。SDK 回调线程应写成 Device，不要挂 SelfTrigger。

```mermaid
stateDiagram
  idle --> busy: trigger fires
  busy --> idle: run returns
  idle --> shutdown: stop
  busy --> shutdown: stop after run
```

输入 / 信号用 `TaskLoop`（对 Module 调继承来的 `wait()` 再 `run()`）：

```cpp
// idle → wait → busy/run → idle，直到 request_stop
TaskLoop<DetectorModule> loop(detector);
loop.start();
loop.request_stop();
loop.join();
```

`TaskLoop` 内部是 `while (!stop) { wait(); if (stop) break; run(); }`。`Module::spin()` 与此相同。SelfTrigger 不要套 `TaskLoop`（`wait` 为空会空转）；相机 `run()` 若自己不阻塞，`spin()` 也会空转。周期源用 `Timer<Count, Period>`（SelfTrigger 派生）：`Timer<2>` / `Timer<2, std::chrono::milliseconds>` 为 2ms，`Timer<1, std::ratio<1>>` / `Timer<1, std::chrono::seconds>` 为 1s。`Period` 可以是 `std::ratio` 或 chrono duration。`wait` 可被 `request_stop` 叫醒，`run()` 里不要再 sleep。读周期 **必须**写 `this->Trigger::period()`，见下节。

也可以从 Application 一次拉起：

```cpp
app.spin();            // 只给混了 enable_thread 的子 Module 开框架线程
app.request_stop();    // 递归停子组件并叫醒 wait；Device 在自己的 override 里 join
```

`ContinuationTrigger` 不混 `enable_thread`：`Application::spin()` 不开它的线程。接续仍写在上游同线程，或用 `spin_once()` 按声明顺序跑到它。两个 Tracker 接续同一个 Gimbal 仍用手写 ChainLoop。

`request_stop()` 叫醒正在 `wait` 的线程。带 `DriveTopic` 的 Trigger 还会 `stop_wait` 端口门铃。IPlugin 的 `request_stop` 还会递归子组件。

## 四种触发器

```cpp
class ITrigger {
  void wait();           // Self / Continuation：空操作
  void request_stop();   // 置 stop，派生类可叫醒 wait
};

class SelfTrigger : public ITrigger {};
template <intmax_t Count, typename Period = std::milli>
class Timer : public SelfTrigger {            // Timer<2> = 2ms；也可 Timer<2, milliseconds>
  static constexpr duration period();         // 用户 run() 必须写 this->Trigger::period()
  void wait();
  void request_stop();
};
template <typename Topic>
class InputTrigger : public ITrigger {        // tact/trigger；DriveTopic = Topic
  using DriveTopic = Topic;
};
class ContinuationTrigger : public ITrigger {};
class SignalTrigger : public ITrigger {
  void wait();     // 阻塞到 notify 或 request_stop
  void notify();   // 可跨线程
  void request_stop();
};
```

```mermaid
flowchart LR
  Self[SelfTrigger] --> RunFn[run]
  DriveIn[DriveTopic InPort generation] --> InputT["InputTrigger Topic"] --> RunFn
  Prev[upstream run returns] --> Cont[ContinuationTrigger]
  Cont --> RunB[B.run same thread]
  Notify[notify] --> SignalT[SignalTrigger] --> RunFn
```

```mermaid
classDiagram
  class ITrigger {
    wait()
  }
  class SelfTrigger
  class InputTrigger
  class ContinuationTrigger
  class SignalTrigger {
    notify()
  }
  class enable_trigger {
    Derived
    Trig
    wait()
    request_stop()
  }
  ITrigger <|-- SelfTrigger
  ITrigger <|-- InputTrigger
  ITrigger <|-- ContinuationTrigger
  ITrigger <|-- SignalTrigger
  enable_trigger <|-- Module
```

### 自触发器

SelfTrigger Module 仍有框架线程，`wait` 为空。合法用法：`run()` 里阻塞 IO（`ioctl`、串口读），由 `spin()` 开的那条线程卡住。外界不能靠 Trigger 叫醒它；停机走 shutdown。

SDK / 回调自带线程的源头写成 Device：无 Trigger，内部线程 `send`，下游 Module 用 `InputTrigger` 换手。见 [Axioms.md](Axioms.md)。

### 计时器 Timer

`Timer` 公开继承 `SelfTrigger`，再经 `enable_trigger` 混进 Module。没有单独的 Timer 成员。`spin()` 调的是继承来的 `wait()`；用户 `run()` 里不要再 sleep。

**规范（必须）：** mixin 上来的函数必须用 `this->来源::函数` 标清来源。`this->period()` 能编过，但看不出是 Trigger 的 API。不要省略限定，不要再放 Timer / Port 成员。类模板里先 `using typename Base::Trigger` / `using typename Base::Port`。

| 来源 | 写法 |
|------|------|
| Trigger（含 Timer） | `this->Trigger::period()` / `this->Trigger::wait()` / `this->Trigger::notify()` |
| Port | `this->Port::get<Topic>()` / `this->Port::send<Topic>()` |
| GlobalBus | `this->GlobalAccess::CreateGlobalBus<Type, Topic>()` |
| LocalBus | `this->LocalAccess::CreateLocalBus<Type, Topic>()` |

```cpp
void GenerateModule::run() {
  const float dt = std::chrono::duration<float>(this->Trigger::period()).count();
  this->Port::send<GenToLpf>(sample);
}
```

完整契约见 [Encapsulation.md](Encapsulation.md)。

### 输入触发

现成实现：`InputTrigger<Topic>`（`tact/trigger/input_trigger.hpp`）。core 看到 `DriveTopic` 后，`wait` 转到 `wait_for_input<Topic>()`，只听该 InPort 的 `generation`（不是等齐所有 InPort）。可以另有只 `get` 的 InPort。`run` 无 Port 参数。其它依赖经 GlobalBus 或 LocalBus。线程 idle 时对 Module `wait()`；DriveTopic 更新 → 立刻 busy / `run`。内核循环用 `TaskLoop`。

### 接续

不是 Port 流水线。在 **前一个 Task 所在线程里直接启动后一个 Task**：A 的 `run` 返回后，同一条线程上立刻、**阻塞地**调用 `B.run()`。B 不另开线程、不 `wait()`、没有自己的 idle。A 的线程在 `B.run` 返回前一直 busy。

```cpp
a.wait();
a.run();  // A
b.run();  // 接续：同线程阻塞跑 B
```

需要并行，或要在 A 阻塞在设备上时跑 B，用输入触发或信号触发，不要用接续。接续两侧频率相同，没有「前后频率不同」的问题。

### 信号触发

自定义何时触发。等待的 Module **公开继承** `SignalTrigger`（经 `enable_trigger`），`notify()` 就在 Module 上。

外界必须持有该 Module 引用：`foo.notify()`。没有引用就唤不醒。不按名字广播。`notify` **不带载荷**；状态经 GlobalBus 或 LocalBus。可从其它线程调用（唤醒 idle 上的 `wait`）。同一边沿要叫醒多个 Module：调用方挨个 `notify()`。Reset 无 Bus 成员，仍收父 App。

```cpp
struct ResetModule : Module<Application, SignalTrigger> {
  explicit ResetModule(Application & parent);
  void run() override;
};

struct Application : tact::Application<> {
  ResetModule reset;
  Application();
  void on_key() { reset.notify(); }
};
```

## 流水线前后频率不同

只出现在 **Port 流水线**（两条潜在线程 + 1-1 槽、无队列）。

- **下游更快**：Module `wait` 直到 DriveTopic 的 InPort generation 变新。下游 idle，不错数据。
- **上游更快**：槽里只能有一份。策略写在 Trigger / `send` 侧，不写进 IPort「无损失」（无损失仍是：交到的就是发出的那份句柄）。

| 策略 | 端口 | 行为 |
|------|------|------|
| 覆盖（流水线） | `OutPort::send` / `InPort::get` | 上游盖槽、不等下游。中间帧可丢。 |
| 阻塞（可靠） | `ResponsePort::deliver` / `RequestPort::take` | 槽深 1。`deliver` 等到对端 `take`。不丢、不排队。 |

不要用加长队列当第三种策略。自触发相机循环里 `send` 走覆盖时，检测 busy 期间槽可以一盖再盖；检测回到 idle 后 `wait` 立刻被当前 generation 叫醒。请求-应答用 `Server` 与 `RequestPort` / `ResponsePort`，不要改流水线 `send`。
