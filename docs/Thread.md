# 线程持有

本文约束谁创建、谁 join 内核线程。公理见 [Axioms.md](Axioms.md)。层级特点见 [Layers.md](Layers.md)。分层见 [Architecture.md](Architecture.md)。何时调用 `run` 见 [Trigger.md](Trigger.md)。装配见 [Encapsulation.md](Encapsulation.md)。

**Trigger 只存在于有框架线程的 Module**（A1）。`enable_trigger` 是那条框架线程的停车位。是否由 `Application::spin()` 开一条内核线程，只看有没有混入 `enable_thread`。

框架线程与自持线程不是同一种东西（A2）：前者框架创建并 join，诊断 JSON 含 `"thread"`；后者 Device 自己持有，框架看不见。

## 谁可以持有线程

| 组件 | `enable_thread` | `spin()` 开线程 | 私有线程 |
|------|-----------------|-----------------|----------|
| Module（SelfTrigger / InputTrigger / SignalTrigger / Timer） | 有 | 是 | 否 |
| Application | 无 | 否（它给子 Module 开线程） | 否 |
| Process / Algorithm | 无 | 否 | 否 |
| `layer::Initial`（Parameter / ParaServer） | 无 | 否 | 否 |
| `layer::Router`（DataFanout / DataSelector） | 无 | 否 | 否 |
| `layer::Device` | 无 | 否 | 可以；框架不创建、不 join |

编译期钉死：只有 `layer::Module` 允许混 `enable_thread` 或 `enable_trigger`。给 Device / Router / Initial / App / Process 混入会 static_assert「只有 Module 可以持有线程」或「只有 Module 可以持有 Trigger」。

「只有 Module 可以持有线程」精确含义：**只有 Module 的线程由框架创建和 join。** Device 可以有自持线程，不进 `owns_thread()`，JSON 不含 `"thread"`。

用户不调用 `owns_thread()`。诊断 JSON `struct_for_view` 的 `capabilities` 在混了 `enable_thread` 时含 `"thread"`。

## spin / spin_once / 停机

- 必须先 `app.init()`：串行走整树（含 Process / Initial / Device）。未 init 则 `run` / `spin` / `spin_once` 抛 `logic_error`。
- `app.spin_once()`：按子表对每个子组件 `spin_once()`。Module 与 Router 都覆盖为 `run()`。Device / Initial / Process 用默认空实现；父 Module 不自动递归 Process。
- `app.spin()`：只给直接子组件中 `owns_thread()` 为真的开线程，跑该组件的 `spin()`（`wait` → `run`，同 TaskLoop）。无 `enable_thread` 的组件不会被拉起。
- Router 要持续工作：由某个带 `enable_thread` 的 Module 在 `run()` 里同步调用 `router.run()`。
- Process 要跑：由父 `Module::run()` 同步调用。
- Device 要持续工作：靠自持线程 `send`；下游用 Module + `InputTrigger` 换手。
- `request_stop()` 置停、叫醒触发器和所有 Module 端口上的等待、递归子组件，然后 `spin()` join 框架线程。Device 必须在自己的 `request_stop` 里停 SDK 并 join 自持线程。

## 与 Port 的关系

Sink 等 Module 可以听数据门铃并占框架线程。DataSelector / DataFanout 做端口合并 / 分发，不占线程。Device 从自持线程 `send`，不占框架线程。控制线是普通 `InPort`，不是 Router 上的 `InputTrigger`。

## 并发读取与销毁顺序

- `InPort::handle()` 返回独立的共享句柄。需要跨线程传递或跨多次读取保存载荷时，持有该句柄，或持有 `GlobalBus::at(t)` 返回的句柄。
- `InPort::get()` 和 `GlobalBus::latest()/value()` 为每个读线程保留一份载荷。其他线程覆盖槽位或淘汰样本不会使本次读取失效。同一线程再次调用同一对象的这些裸指针或引用接口时，上一份保护会被替换。线程退出或对象销毁后不得继续使用返回值。
- 保护槽按对象分配，首次读取可能分配内存。槽数随并发读者峰值增长，退出线程的槽可复用，旧载荷可能保留到复用或对象销毁。
- 同一个 Application 接受多个停机请求，只有第一次请求递归调用子组件。等停机调用和 `spin()` 所在线程都返回，再销毁端口及组件。框架不支持在其他线程仍访问端口时直接销毁端口。
