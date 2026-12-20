# 触发机制

[文档首页](api/index.html) · [API 参考](api/index.html#api) · [触发器](api/triggers.html)

本文约束何时调用 Module 的 `run`。公理见 [Axioms.md](Axioms.md)。分层见 [Architecture.md](Architecture.md)，数据走 Port / Wire、GlobalBus / LocalBus 见 [Dataflow.md](Dataflow.md)，封装见 [Encapsulation.md](Encapsulation.md)，谁持有内核线程见 [Thread.md](Thread.md)。

Trigger 是 **Module 框架线程的停车位**：`wait` 挂起这条线程，门铃 / `notify` 叫醒，再 `run` 一拍。不运数据：图像、检测走 Port；坐标系经 GlobalBus；状态机走 LocalBus。只有 Module 可混 `enable_trigger`。Router / Initial / Device 无 Trigger。框架是否开线程看 `enable_thread`，见 [Thread.md](Thread.md)。

## 潜在线程与状态机

每个 Module 的 **Task**（`run` 所在的执行流）有 idle / busy / shutdown 状态。框架线程只看 `enable_thread`，见 [Thread.md](Thread.md)。

- 每个 Module（自触发 / 输入 / 信号）混了 `enable_thread`：`Application::spin()` 开一条会等待的内核线程。
- **Process 不占新线程、也没有 Trigger**：由父 `Module::run()` 同步调用。
- Router / Initial / Device 无 Trigger，也无 `enable_thread`。Device 的持续运行靠自持线程。

触发一旦成立，**立刻**进入 `run`，不等调度器排队。不要做成 ROS executor，不要按名字注册 callback。

线程状态：

| 状态 | 含义 |
|------|------|
| idle | 在 Trigger 上等待 |
| busy | 正在执行 `run`（包括同步调用内部 Process） |
| shutdown | 正在/已经停，不再接触发 |

自触发 Module 的框架 `wait()` 为空，`run()` 必须自己阻塞（ioctl 等）；否则 `spin()` 空转。SDK 回调线程应写成 Device，不要挂 SelfTrigger。

```mermaid
stateDiagram
  idle --> busy: trigger fires
  busy --> idle: run returns
  idle --> shutdown: stop
  busy --> shutdown: stop after run
```

## 如何选择等待条件

| 事件 | 触发方式 | 典型场景 |
|---|---|---|
| 设备调用自身阻塞 | SelfTrigger | 相机等待下一帧 |
| 固定时间间隔 | Timer | 周期采样、控制 |
| 指定端口有新数据 | InputTrigger | 图像到达后检测 |
| 外部明确通知 | SignalTrigger | 重置状态 |

信号只负责唤醒，数据通过端口或总线传递。自触发模块若没有阻塞操作，会持续占用 CPU。定时器已经负责等待，业务计算中避免重复休眠。

```mermaid
flowchart LR
  Self[SelfTrigger] --> RunFn[run]
  DriveIn[DriveTopic InPort generation] --> InputT["InputTrigger Topic"] --> RunFn
  Notify[notify] --> SignalT[SignalTrigger] --> RunFn
  RunFn --> Proc[Process same thread]
```

```mermaid
classDiagram
  class ITrigger {
    wait()
  }
  class SelfTrigger
  class InputTrigger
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
  ITrigger <|-- SignalTrigger
  enable_trigger <|-- Module
```

## 流水线前后频率不同

下游更快时，它会等待指定输入更新。上游更快时，普通端口会覆盖旧帧。若业务要求逐次确认，应选择 [可靠交付](api/ports.html)，并保证接收方能够独立运行。
