# 组件层级与选型

[文档首页](api/index.html) · [API 参考](api/index.html#api) · [组件与装配](api/components.html)

本文介绍六种层级的特点。什么允许、什么禁止，仍以 [Axioms.md](Axioms.md) 为准。能力包与目录见 [Architecture.md](Architecture.md)。谁开线程见 [Thread.md](Thread.md)。何时 `run` 见 [Trigger.md](Trigger.md)。怎么装配见 [Encapsulation.md](Encapsulation.md)。数据三条路见 [Dataflow.md](Dataflow.md)。

六种层级是**同一类组件**的不同标签，不是六套对象模型。差异只来自打开了哪些能力、以及谁负责反复调用 `run()`。

不是组件的东西：Port、Trigger、Memory、Bus、Wire、Highest。它们不是一层。

```mermaid
flowchart TB
  Highest[Highest 无实例]
  App[Application]
  Mod[Module]
  Dev[Device]
  Rtr[Router]
  Ini[Initial]
  Proc[Process]
  Highest --> App
  App --> Mod
  App --> Dev
  App --> Rtr
  App --> Ini
  Mod --> Proc
```

链条：`Highest` → Application → Module | Device | Router | Initial。**Process 只挂 Module，与 Module 不平级。**

## 对照

| 层级 | 挂在哪 | Port | Bus | Trigger | 框架线程 | 谁反复调 `run` |
|------|--------|------|-----|---------|----------|----------------|
| Application | 链顶 | 接线表 `enable_wire` | Global | 无 | 无（给子 Module 开） | 不跑自己的计算 |
| Module | Application | 有 | Global + Local | 有 | 有 `enable_thread` | `spin()`：`wait` → `run` |
| Process | Module | 无 | 沿 `parent()` 追溯 | 无 | 无 | 父 `Module::run()` 同步调用 |
| Initial | Application | 无 | Global；独有 `init_memory` | 无 | 无 | 不反复跑，只 `init()` 一次 |
| Router | Application | 有 | 无 | 无 | 无 | 某条已有执行流同步调；`spin_once` = `run` |
| Device | Application | 可空 | Global + Local | 无 | **无** | 用户自己的设备循环里调 `run` / `send`；`app.spin()` 跳过 |

默认能力组合见 [组件与装配](api/components.html)。没打开的能力在该类型上不存在。

**Bus 是口，Memory 是槽；有口不必有槽。** 用户只调 `Create*Bus`。`enable_memory` 才是 Bank 宿主。Process / Initial 有 Bus、自己没有 Memory；Module / Device 的 GlobalBus 也落到 App 那一份槽上。Bank 不是用户写的类型。

## 怎么选

1. 要不要框架线程按时 `wait` → `run`？要 → **Module**。同线程后续步骤 → **Process**。
2. 只在启动填一次共享初值？→ **Initial**。
3. 只做端口一对多 / 多对一，不碰 Bus、不占线程？→ **Router**。
4. 执行流在 SDK / 驱动手里，要 `send` 或写 Bus，但不要框架线程？→ **Device**。
5. 装配根 → **Application**。

禁止（详见公理）：

- Device / Router / Initial / Process / Application 混 `enable_thread` 或 `enable_trigger`。
- 把 Process 做成 Application 的子组件，与 Module 平级。
- Module / Device 上调 `init_memory`。
- 自持的设备循环调用其它 Module 的 `run()`。
- 未 `Application::init()` 就 `run` / `spin` / `spin_once`。

## 容易混淆的选择

- **Module 与 Device**。需要框架安排等待和唤醒时选 Module。SDK 已持有循环时选 Device，由设备管理停止和回收。
- **Module 与 Process**。检测后紧接着解算，且两步共享同一线程时，把解算放进 Process。若两者需要独立调度，则分成两个 Module。
- **Router 与 Module**。只按控制值分发或选择数据时使用 [Router](api/router.html)。需要读取共享状态才能决定路径时，由 Module 计算控制值。
- **Initial 与 Parameter**。只写一次的共享初值交给 Initial。需要加载 YAML 或在线更新时使用 [Parameter](api/parameters.html)。
