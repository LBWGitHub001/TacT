# 线程持有与停机

[文档首页](api/index.html) · [API 参考](api/index.html#api) · [生命周期与线程](api/lifecycle.html)

本文约束谁创建、谁 join 内核线程。公理见 [Axioms.md](Axioms.md)。层级特点见 [Layers.md](Layers.md)。分层见 [Architecture.md](Architecture.md)。何时调用 `run` 见 [Trigger.md](Trigger.md)。装配见 [Encapsulation.md](Encapsulation.md)。

**Trigger 只存在于有框架线程的 Module**（A1）。`enable_trigger` 是那条框架线程的停车位。是否由 `Application::spin()` 开一条内核线程，只看有没有混入 `enable_thread`。

框架线程与自持线程不是同一种东西（A2）：前者框架创建并 join，诊断 JSON 含 `"thread"`；后者 Device 自己持有，框架看不见。

## 谁可以持有线程

| 组件 | `enable_thread` | `spin()` 开线程 | 私有线程 |
|------|-----------------|-----------------|----------|
| Module（SelfTrigger / InputTrigger / SignalTrigger / Timer） | 有 | 是 | 否 |
| Application | 无 | 否（它给子 Module 开线程） | 否 |
| Process / Algorithm | 无 | 否 | 否 |
| `layer::Initial` | 无 | 否 | 否 |
| `layer::Router`（DataFanout / DataSelector） | 无 | 否 | 否 |
| `layer::Device` | 无 | 否 | 可以；框架不创建、不 join |

编译期钉死：只有 `layer::Module` 允许混 `enable_thread` 或 `enable_trigger`。给 Device / Router / Initial / App / Process 混入会 static_assert「只有 Module 可以持有线程」或「只有 Module 可以持有 Trigger」。

## 启动与停止

先串行完成组件初始化。同步测试时按登记顺序执行一拍；持续运行时，每个 Module 有自己的等待循环。Router 和 Process 由已有执行流调用。

停止请求会唤醒等待中的模块。设备必须自行停止 SDK 并回收私有线程。等所有停止调用和运行线程都返回后，再销毁组件。

## 与 Port 的关系

Sink 等 Module 可以听数据门铃并占框架线程。DataSelector / DataFanout 做端口合并 / 分发，不占线程。Device 从自持线程 `send`，不占框架线程。控制线是普通 `InPort`，不是 Router 上的 `InputTrigger`。

## 并发读取

跨线程或跨多次读取保留载荷时，应持有独立的共享句柄。同一线程再次读取同一对象时，先前裸指针或引用的保护可能被替换。具体有效期见 [总线与存储](api/memory.html)。
