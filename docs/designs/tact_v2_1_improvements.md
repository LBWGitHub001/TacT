# TacT v2.1 核心业务痛点改进（四项合并设计）

*   **Author:** lbw
*   **Status:** Proposed
*   **Date:** 2026-12-23

--------------------------------------------------------------------------------

## Overview

本设计针对 RoboMaster 自瞄工程（`auto_aim_debug_mpc`）的实测反馈，在 TacT v2.1 中合并落地四项高优先级核心改进：
1. **`InPort` 显式区分粘性与消费语义**：保留 `get()` 兼容，新增 `peek()` / `peek_handle()`（保持最新值）与 `consume()` / `consume_handle()`（按 generation 消费一次即清空），保留 `E1011` 对可靠端口 `RequestPort::take()` 的编译期保护。
2. **GSM 最小权限句柄与 `InitBus` 补齐**：为 `GlobalBus` / `GlobalRead` / `GlobalRW` 补齐 `latest_handle()`，为所有总线句柄补齐 `bound()`，并将 `TransformBus` 句柄接入 `InitBus`，彻底减少业务模块与 `Device` 中的裸 `GlobalBus*`。
3. **`ParamTable` 双模式热调参**：同时提供 `ParamRef<T>`（类指针原子句柄，热路径直接 `*kp` 读取 OmniScope 热调参结果，零样板代码）与 `ParamWatcher`（按点号前缀拉取局部版本号，支持强耦合/派生对象安全成组热重载）。
4. **`check_application` 全量组件兼容**：允许无 `PortsTuple` 的合法 TacT 组件（如 `Initial`）统一传入 `check_application<...>()`，同时继续在编译期拒绝非 TacT 类型。

## The Problem

在 `auto_aim_debug_mpc` 实际业务开发中，暴露出四个直接影响正确性、线程安全与开发体验的痛点：
1. **`InPort` 隐式粘性语义容易引发误解**：在 `PlannerModule`（10ms 定时触发）读取低频上游 `TrackToPlan` 的场景下，现有 `InPort::get()` 始终返回最新快照（粘性语义），但 API 命名未显式表达“保持最新值”还是“消费一次即清空”，业务方无法在事件消费场景下按代去重。
2. **GSM 最小权限句柄能力不完整**：`GlobalBus` 缺少 `latest_handle()`，跨线程传递最新值时受限于 `latest()` 的线程局部 `ReaderPins`；`WriteOnly` / `ReadWrite` 与 `LocalBus` 句柄缺少 `bound()` 防御性检查；新引入的 `TransformBus` 尚未接入 `InitBus`，导致驱动层与 `Device` 仍容易退回裸指针。
3. **热调参样板代码多且缺少双模式支持**：OmniScope 通过 `ParamModule` 热更新 `ParamTable` 后，业务 `Process` 目前只能在高频热路径手动轮询全局 `generation` 并重建整个参数结构体——对简单标量调参过于繁琐，而对只关心局部前缀的模块又存在无效重建。
4. **`check_application` 拒绝无 Port 组件**：`Initial<Parent>` 没有 `PortsTuple`，导致应用层写 `static_assert(tact::check_application<...>())` 时被迫遗漏 `ParamsInitial` 等组件，容易造成漏检。

## Goals

*   **`InPort` 语义显式化**：保留 `get()` 作为 `peek()` 兼容别名，新增 `peek()` / `peek_handle()` 与 `consume()` / `consume_handle()`；`consume` 线程安全按 generation 去重，且 `peek()` 不推进 `consume` 游标；零破坏性，保留 `E1011` 对 `RequestPort::take()` 的保护。
*   **GSM 句柄与 `InitBus` 完备化**：`GlobalBus` / `GlobalRead` / `GlobalRW` 新增 `latest_handle() -> std::optional<DataHandle<Type>>`；所有 Global/Local/Transform 总线句柄均提供 `bound()`；`InitBus` 支持 `TransformBus::ReadOnly` / `WriteOnly`。
*   **`ParamTable` 双模式热调参**：
    *   `ParamRef<T>`（`ref<T>(key)`）：基于稳定原子槽位的类指针只读句柄，热路径直接 `*ref` 无锁读取 OmniScope 热调参结果，零额外代码；
    *   `ParamWatcher`（按点号前缀局部版本号）：读端自身线程 O(1) 无锁调用 `changed()`，首次调用返回 `true`，监听不存在前缀时直接抛异常（fail-fast）；
    *   对 `ParamTable::get(key)` 非 `const` 重载标记 `[[deprecated]]` 防止绕过 `set()`。
*   **`check_application` 全量组件兼容**：通过 `has_ports_tuple<C> || std::is_base_of_v<IPlugin, C>` 兼容 `Initial` 等无 Port 合法组件及现有单测 Mock，同时在编译期拒绝 `int` 或普通结构体等非 TacT 类型。

## Non-Goals

*   不修改 `RequestPort` 的可靠交付 ack 协议与 `enable_port::take()` 语义。
*   不引入写线程同步触发的跨线程 push 回调式参数通知。
*   不将 `GlobalBus` 句柄改为 `shared_ptr` 拥有语义。
*   不改变 `ParamTable` 运行期“键冻结、类型不可变”的既有契约。

## Open Questions

当前无未决问题（所有核心取舍已在 `concepts_brief.md` 阶段确认）。

## Critical User Journeys (CUJs)

### CUJ 1: 高频定时模块粘性读取与事件模块单次消费

*   **Given**: 上游模块以 100Hz 向 `OutPort<TrackData, "TrackToPlan">` 发布数据。
*   **When**: 1000Hz `PlannerModule` 调用 `peek<"TrackToPlan">()`，同时另一个事件处理模块调用 `consume<"TrackToPlan">()`。
*   **Then**: `peek()` 在新帧到达前持续返回最新有效数据且不推进消费游标；`consume()` 对每一代新数据仅返回一次有效载荷，在下一代到达前返回空，且不影响 `RequestPort::take()` 的 `E1011` 编译期检查。

### CUJ 2: 驱动层通过 `InitBus` 绑定最小权限句柄并安全跨线程传递最新值

*   **Given**: `UartModule` 与 `PlannerModule` 分别持有 `GlobalWrite` / `GlobalRead` 与 `TransformBus::WriteOnly` 句柄。
*   **When**: 在 `init()` 中统一调用 `InitBus(...)` 完成绑定，异步线程启动前调用 `bound()` 检查，读端调用 `latest_handle()` 获取共享所有权句柄并传递至下游处理。
*   **Then**: 业务代码中无需出现裸 `GlobalBus*`；`latest_handle()` 返回的 `DataHandle` 在锁释放及跨线程传递后生命周期安全。

### CUJ 3: OmniScope 热调参（`ParamRef` 零代码热调参 + `ParamWatcher` 安全成组重载）

*   **Given**: `Parameter` 已从 YAML 加载包含 `"gimbal.kp"`、`"gimbal.kd"` 与 `"ekf.q"` 的参数表。
*   **When**:
    1. 控制器在 `init()` 中通过 `auto kp = params.ref<double>("gimbal.kp")` 获取只读句柄，在 `run()` 中直接使用 `*kp`；OmniScope 外部调用 `Parameter::set("gimbal.kp", 2.5)`。
    2. 滤波器持有监听 `"ekf"` 前缀的 `ParamWatcher`，在 `run()` 中调用 `watcher.changed()`；OmniScope 仅修改 `"gimbal.kp"`，随后修改 `"ekf.q"`。
*   **Then**: 控制器无需任何轮询代码即在下一次 `*kp` 读到 `2.5`；滤波器的 `watcher.changed()` 首次返回 `true`，在 `"gimbal.kp"` 变化时返回 `false`，仅在 `"ekf.q"` 变化时返回 `true`；若监听不存在的前缀则立即抛出异常。

### CUJ 4: `check_application` 统一校验含 `Initial` 的全量组件

*   **Given**: 应用层定义了 `ParamsInitial`（继承 `Initial`）、`ParamModule`（纯 `Timer`）与带端口的业务 `Module`。
*   **When**: 应用层写出 `static_assert(tact::check_application<ParamsInitial, ParamModule, VisionModule>())`。
*   **Then**: 编译通过；若误将非 TacT 类型（如 `int` 或普通 struct）传入，仍在编译期通过 `static_assert` 拒绝。

## Technical Plan (Architecture)

四项改进分别落在端口层（`tact/port/` + `tact/core/plugin/enable_port.hpp`）、总线层（`tact/core/memory/` + `tact/core/plugin/enable_bus.hpp`）、参数层（`tact/component/param_table.hpp` + `parameter.hpp`）与静态检查层（`tact/core/check/check_application.hpp`），彼此解耦、向后兼容。

```mermaid
flowchart TB
  subgraph Port["1. InPort 显式粘性/消费"]
    Out["OutPort::snapshot()\n{handle, generation}"]
    In["TypedInPort\nlast_taken_ (无条件存在, mu_ 保护)"]
    Out --> In
    In -->|"peek() / get()"| Sticky["粘性读取 (不推进游标)"]
    In -->|"consume() / consume_handle()"| Once["按 generation 消费一次"]
  end

  subgraph Bus["2. GSM 句柄与 InitBus"]
    GB["GlobalBus / GlobalRead / GlobalRW\n+ latest_handle() + bound()"]
    IB["InitBus(...)\n支持 Global / Local / TransformBus"]
    GB --> IB
  end

  subgraph Param["3. ParamTable 双模式热调参"]
    Set["Parameter::set(key, val)"]
    Slots["稳定原子槽位 (std::atomic<T> / string 锁槽)"]
    Snap["ParamTable 不可变快照\n+ prefix_generations_ (按点号切分)"]
    Set -->|"同步写入"| Slots
    Set -->|"生成快照"| Snap
    Slots -->|"ParamRef<T> (*kp)"| ZeroCode["热路径零代码无锁读取"]
    Snap -->|"ParamWatcher::changed()"| GroupReload["安全成组热重载"]
  end

  subgraph Check["4. check_application 全组件兼容"]
    Trait["has_ports_tuple<C> || is_base_of<IPlugin, C>"]
    Map["component_ports_tuple_t<C>\n无 PortsTuple -> std::tuple<>"]
    Trait --> Map
  end
```

### 1. `InPort` 显式区分 `peek()` 与 `consume()`

*   **`TypedInPort<Type, Topic>`（`tact/port/in_port.hpp`）**：
    *   新增无条件成员变量 `std::uint64_t last_taken_ = 0;`（不依赖 `#if TACT_RUNTIME_STATS`）。
    *   **粘性读取（`const`）**：
        *   `DataHandle<Type> peek_handle() const`：等价于现有 `handle()`，读取 `out->snapshot().handle`，**不修改 `last_taken_`**。
        *   `const Type * peek() const`：等价于现有 `get()`（`get()` 保留为 `peek()` 的内联别名，保持 2.0 兼容）。
    *   **单次消费（非 `const`）**：
        *   `DataHandle<Type> consume_handle()`：获取 `out->snapshot()` 后，在 `mu_` 锁内比较 `sample.generation == 0 || sample.generation == last_taken_`；若相同则返回空 `DataHandle<Type>{}`，否则更新 `last_taken_ = sample.generation` 并返回 `sample.handle`（多线程并发调用也保证每代仅被消费一次）。
        *   `const Type * consume()`：调用 `consume_handle()`，若非空则通过 `readers_.Pin` 返回指针，否则返回 `nullptr`。
*   **`enable_port` 快捷入口（`tact/core/plugin/enable_port.hpp`）**：
    *   新增 `peek<Topic>()`、`peek_handle<Topic>()`、`consume<Topic>()`、`consume_handle<Topic>()`（同时支持字符串字面量 `"Name"` 转发），限定用于 `FindKind::StreamIn`（`InPort`）。
    *   **保留 `enable_port::take<Topic>()` 专属于 `RequestPort`（`FindKind::ReliableIn`）**，完整保留 `[TACT-E1011]` 编译期契约与既有负向编译测试。

### 2. GSM 最小权限句柄与 `InitBus` 补齐

*   **`GlobalBus` / `GlobalMemory`（`tact/core/memory/bus.hpp`、`tact/memory/global_memory.hpp`）**：
    *   在 `GlobalBus<Type, Topic>`、`GlobalBus::ReadOnly`、`GlobalBus::ReadWrite` 上新增 `std::optional<DataHandle<Type>> latest_handle() const`：持短锁返回 `samples_.back().handle`（表空返回 `std::nullopt`），跨线程传递零拷贝且生命周期安全。
    *   为 `GlobalBus::WriteOnly`、`GlobalBus::ReadWrite` 以及 `LocalBus` 的三种句柄补齐 `bool bound() const noexcept`。
*   **`InitBus` 支持 `TransformBus`（`tact/core/plugin/enable_bus.hpp`）**：
    *   在 `enable_bus_init` 中通过 trait 检测句柄是否为 `tact::tf::TransformBus<Edge>::ReadOnly` 或 `WriteOnly`（例如检测 `Handle::edge_type` 与 `Handle::scope_type` 或专用 tag `is_transform_handle`），在绑定分支中调用 `bank.ensure_custom<TransformMemory<Edge>, ...>`（或委托 `tact::tf::transform_reader`/`transform_writer`）完成绑定。
    *   使 `Module` 与 `Device` 均可使用同一套 `InitBus(bus1, tf_writer, ...)` 语法完成最小权限句柄绑定。

### 3. `ParamTable` 双模式热调参（`ParamRef<T>` + `ParamWatcher`）

*   **模式一：`ParamRef<T>`（类指针原子句柄，零代码热调参）**：
    *   在 `ParamTable` 建表时，由内部共享存储 `ParamLiveStore`（`std::shared_ptr<ParamLiveStore>`，随 `ParamTable` 快照共享同一份地址稳定的槽位表）为每个键分配终身不变的槽位：
        *   `int64_t` / `double` / `bool`：直接存储 `std::atomic<T>`；
        *   `std::string`：使用 `std::mutex` + `std::string`（或 `std::shared_ptr<const std::string>` 原子交换）保护读写。
    *   `ParamRef<T>` 持有指向该键稳定槽位的只读指针（以及保活 `std::shared_ptr<const ParamLiveStore>` 或绑定至 `Application` 生命周期）：
        *   算术/布尔类型解引用 `*ref` / `ref.get()` / `operator T()` 为单条 `std::atomic<T>::load(std::memory_order_relaxed)`，纳秒级无锁读取。
        *   在 `ParamTable` 与 `ParamReader` 上提供 `ParamRef<T> ref(const std::string & key) const`（键不存在或类型不匹配时与 `get<T>` 一致抛出 `std::runtime_error`）。
    *   `Parameter::set(key, value)` 在更新新快照的同时，向对应键的稳定槽位执行 `store`，使所有已绑定的 `ParamRef<T>` 立即生效。
*   **模式二：`ParamWatcher`（按点号前缀拉取局部版本号，安全成组重载）**：
    *   `ParamTable` 内部新增 `std::unordered_map<std::string, std::uint64_t> prefix_generations_`。
    *   建表时为每个键的所有点号祖先前缀初始化版本号为 `1`（例如 `"ekf.q.x"` 初始化 `""`、`"ekf"`、`"ekf.q"`、`"ekf.q.x"`）。
    *   每次 `set(key, value)` 递增全局 `generation_` 的同时，按点号边界切分并递增 `key` 的所有祖先前缀版本号（$O(\text{depth})$），避免 `"ekf"` 误匹配 `"ekf2.x"`。
    *   规范化前缀：自动去除末尾多余的 `'.'`（如 `"ekf."` 等价于 `"ekf"`）。
    *   提供 `ParamWatcher`（可由 `ParamReader::watch(prefix)` 构造）：
        *   构造或首次检查时校验前缀存在于 `prefix_generations_` 中，**不存在则直接抛出 `std::runtime_error`（fail-fast）**。
        *   内部记录 `last_gen_ = 0`；`bool changed()` 读取当前快照中该前缀的版本号，若 `cur_gen != last_gen_` 则更新 `last_gen_ = cur_gen` 并返回 `true`（首次调用必然返回 `true`），否则返回 `false`。
*   **防绕过保护**：
    *   对 `ParamTable::get(const std::string & key)` 的非 `const` 重载标记 `[[deprecated("请使用 set() 修改参数以保证 ParamRef 与前缀版本号同步")]]`。

### 4. `check_application` 全量组件兼容

*   **修改 `tact/core/check/check_application.hpp`**：
    *   定义合法组件判定 trait：`is_valid_app_component<C> = has_ports_tuple<C>::value || std::is_base_of_v<IPlugin, C>`。
    *   定义端口元组提取 trait：`component_ports_tuple_t<C>`——若 `has_ports_tuple<C>::value` 为真则取 `typename C::PortsTuple`，否则映射为 `std::tuple<>`。
    *   更新 `check_application<Components...>()`：对每个组件先 `static_assert(is_valid_app_component<Comp>, "check_application 含非法组件")`，再用 `component_ports_tuple_t<Comp>` 拼接所有端口进行配对检查。
    *   结果：`Initial<Parent>`、纯 `Timer` `Module`、`Device<Parent>` 以及既有单测中仅定义 `PortsTuple` 的 Mock 组件全部兼容；传入 `int` 或普通结构体仍在编译期报错。

## Alternatives Considered

### Alternative A: 在 `InPort` 上复用 `take()` 命名并放宽 `enable_port::take()` 的 `E1011` 限制

*   **Pros**: 与队列常见术语 `peek`/`take` 一致。
*   **Cons**: `enable_port::take()` 已专属于 `RequestPort`（可靠交付带 ack），放宽 `E1011` 会破坏既有负向编译测试，且容易让新手混淆流式无 ack 消费与可靠交付消费。
*   **Reason for Rejection**: Rejected by author: 选择 `consume()` / `consume_handle()`，零破坏性且完整保留 `E1011` 对 `RequestPort::take()` 的编译期保护。

### Alternative B: `ParamTable` 采用写端同步回调（Push `subscribe`）通知参数变化

*   **Pros**: 业务方注册回调后无需在 `run()` 中写 `if (changed())`。
*   **Cons**: 回调运行在 `ParamModule` 写入线程，直接修改业务 `Process` 成员变量会引入跨线程数据竞争（UB），迫使业务方加锁；慢回调还会阻塞参数线程。
*   **Reason for Rejection**: Rejected by author: 采用双模式无锁拉取方案——简单标量用 `ParamRef<T>` 零代码直接热调参，强耦合结构体用 `ParamWatcher::changed()` 在业务自身线程安全成组重载。

### Alternative C: `InPort::consume()` 直接清空上游 `OutPort` 槽位

*   **Pros**: `InPort` 无需维护 `last_taken_` 游标。
*   **Cons**: 读端反向修改写端槽位会引入额外写锁竞争，且破坏 `peek()` 粘性观测与 `RuntimeStats` 统计一致性。
*   **Reason for Rejection**: Rejected by author: 在 `TypedInPort` 本地维护 `last_taken_` 游标按 generation 去重，读端不反向修改 `OutPort`。

### Alternative D: `check_application` 仅使用 `std::is_base_of_v<IPlugin, C>` 判定合法组件

*   **Pros**: 写法更短，无需联合判断 `has_ports_tuple`。
*   **Cons**: 现有单元测试中存在大量不继承 `IPlugin`、仅定义 `PortsTuple` 的轻量 Mock 组件，改用单一 `IPlugin` 检查会导致既有单测大面积编译失败。
*   **Reason for Rejection**: Rejected by author: 采用 `has_ports_tuple<C> || std::is_base_of_v<IPlugin, C>`，兼顾 `Initial` 支持与既有单测兼容性。

--------------------------------------------------------------------------------

## Non-Functional Requirements

*   **性能与并发安全**：
    *   `ParamRef<T>`（算术/布尔类型）热路径读取为单条 `std::atomic<T>::load(relaxed)`，无锁、无堆分配、无字符串查找；`ParamWatcher::changed()` 为无锁整数比较。
    *   `TypedInPort::consume_handle()` 在短锁 `mu_` 保护下比较并推进 `last_taken_`，多线程并发消费同一端口不会重复返回同一 generation。
    *   `GlobalBus::latest_handle()` 在短锁内拷贝 `DataHandle<Type>`（`shared_ptr`），锁释放后跨线程传递安全。
    *   全部新增并发路径需在 ASan 与 TSan 下零报错通过。
*   **向后兼容**：
    *   `InPort::get()`、`RequestPort::take()`、`ParamReader::get<T>()` 与既有 `check_application` 单测全部保持 100% 向后兼容；仅对 `ParamTable::get(key)` 非 `const` 重载增加 `[[deprecated]]` 告警。

--------------------------------------------------------------------------------

## Detailed Implementation Plan

### Target Files to Create/Modify

#### 1. `tact/port/in_port.hpp` 与 `tact/core/plugin/enable_port.hpp` (Modify)
*   **Type / Scope**: C++20 核心头文件（`InPort` 与端口访问混入）
*   **Proposed Changes**:
    *   `in_port.hpp`：在 `TypedInPort<Type, Topic>` 中新增无条件成员 `std::uint64_t last_taken_ = 0;`；新增 `peek_handle() const`（等价于 `handle()`，不推进 `last_taken_`）、`peek() const`（等价于 `get()`）、`consume_handle()`（`mu_` 锁内按 `sample.generation` 去重并推进 `last_taken_`）、`consume()`（pin 住 `consume_handle()` 返回的载荷，空则返回 `nullptr`）。
    *   `enable_port.hpp`：新增 `peek<Topic>()`、`peek_handle<Topic>()`、`consume<Topic>()`、`consume_handle<Topic>()`（含字面量 `"Name"` 重载），限定 `FindKind::StreamIn`；保持 `take<Topic>()` 专属于 `RequestPort`（`FindKind::ReliableIn`）不变。
    *   **Rationale**: 显式区分粘性读取与单次消费语义，保持 2.0 兼容并完整保留 `E1011` 保护。

#### 2. `tact/core/memory/bus.hpp`、`tact/core/memory/local_bus.hpp`、`tact/memory/global_memory.hpp` (Modify)
*   **Type / Scope**: C++20 核心头文件（GSM 与 LocalBus 句柄）
*   **Proposed Changes**:
    *   `bus.hpp` & `global_memory.hpp`：在 `GlobalBus<Type, Topic>`、`GlobalBus::ReadOnly`、`GlobalBus::ReadWrite` 上新增 `std::optional<DataHandle<Type>> latest_handle() const`；在 `GlobalBus::WriteOnly`、`GlobalBus::ReadWrite` 上补齐 `bool bound() const noexcept`。
    *   `local_bus.hpp`：为 `LocalBus::ReadOnly`、`WriteOnly`、`ReadWrite` 补齐 `bool bound() const noexcept`。
    *   **Rationale**: 支持跨线程安全持有最新载荷句柄，并统一所有总线句柄的防御性绑定检查。

#### 3. `tact/core/plugin/enable_bus.hpp` 与 `tact/tf/tf_memory.hpp` (Modify)
*   **Type / Scope**: C++20 核心头文件（`InitBus` 绑定与 `TransformBus` 适配）
*   **Proposed Changes**:
    *   `tf_memory.hpp`：在 `TransformBus<Edge>::ReadOnly` 与 `WriteOnly` 上标注静态标志（如 `static constexpr bool is_transform_handle = true; static constexpr bool is_read = ...; static constexpr bool is_write = ...;`）及 `bind_from(GlobalMemoryBank & bank)` 辅助方法。
    *   `enable_bus.hpp`：在 `enable_bus_init::InitBus` 的单句柄绑定分发中，若检测到 `Handle::is_transform_handle`，则从宿主 `GlobalMemoryBank` 调用 `Handle::bind_from(bank)` 完成绑定，使 `Module` 与 `Device` 均可统一用 `InitBus(...)` 绑定 Global / Local / TransformBus 句柄。
    *   **Rationale**: 消除 `Device` 与业务模块中的裸 `GlobalBus*` 与手动 `transform_writer`/`transform_reader` 样板代码。

#### 4. `tact/component/param_table.hpp` 与 `tact/component/parameter.hpp` (Modify)
*   **Type / Scope**: C++20 组件头文件（`ParamTable`、`ParamRef<T>`、`ParamWatcher`、`ParamReader`）
*   **Proposed Changes**:
    *   `param_table.hpp`：
        *   新增 `ParamLiveStore`（`std::shared_ptr<ParamLiveStore>` 随 `ParamTable` 快照共享）：建表时为每个键创建地址稳定的槽位（`int64_t`/`double`/`bool` 用 `std::atomic<T>`，`std::string` 用 `std::mutex` + `std::string`）。
        *   新增 `ParamRef<T>`：持有 `std::shared_ptr<const ParamLiveStore>` 与对应槽位指针，提供 `T get() const`、`T operator*() const`、`operator T() const`（算术/布尔为单条 `atomic::load(relaxed)`）。
        *   新增 `prefix_generations_`（`std::unordered_map<std::string, std::uint64_t>`）：建表时为所有键的祖先点号前缀初始化为 `1`，`set(key, value)` 时同步更新稳定槽位并按点号边界递增所有祖先前缀版本号（含 `""`、`"a"`、`"a.b"`、`"a.b.c"`）。
        *   新增 `ParamTable::ref<T>(key) const -> ParamRef<T>` 与 `ParamTable::prefix_generation(prefix) const -> std::uint64_t`（自动规范化末尾 `'.'`，前缀不存在时抛出 `std::runtime_error`）。
        *   对非 `const` `ParamTable::get(key)` 标记 `[[deprecated]]`。
    *   `parameter.hpp`：
        *   新增 `ParamWatcher`（持有 `GlobalRead<ParamTable, Topic>`、规范化前缀与 `last_gen_ = 0`）：构造时校验前缀存在（不存在抛异常）；`bool changed()` 读取当前快照前缀版本号，变化时更新 `last_gen_` 并返回 `true`（首次调用必返回 `true`）。
        *   在 `ParamReader` 上新增 `ref<T>(key) -> ParamRef<T>` 与 `watch(prefix) -> ParamWatcher`。
    *   **Rationale**: 同时满足标量零代码热调参（`ParamRef<T>`）与强耦合结构体安全成组热重载（`ParamWatcher`）。

#### 5. `tact/core/check/check_application.hpp` (Modify)
*   **Type / Scope**: C++20 静态检查头文件
*   **Proposed Changes**:
    *   新增 `is_valid_app_component<Comp> = has_ports_tuple<Comp>::value || std::is_base_of_v<IPlugin, Comp>`。
    *   新增 `component_ports_tuple_t<Comp>`（无 `PortsTuple` 的合法组件映射为 `std::tuple<>`）。
    *   更新 `check_application<Components...>()` 使用上述两个 trait。
    *   **Rationale**: 兼容 `Initial` 等无 Port 合法组件及既有单测 Mock，继续编译期拒绝非 TacT 类型。

#### 6. 单元测试与编译失败契约测试 (`tests/`) & 文档 (`CHANGELOG.md`, `docs/`)
*   **Type / Scope**: 单元测试、编译失败测试与文档
*   **Proposed Changes**:
    *   `tests/unit/in_port_consume_test.cpp`（或扩展现有端口单测）：覆盖 `peek()`/`get()` 粘性、`consume()`/`consume_handle()` 按代去重、`peek()` 不推进游标、多线程并发 `consume()` 不重复消费、以及 `RequestPort::take()` `E1011` 不受影响。
    *   `tests/unit/memory_test.cpp`：补充 `GlobalBus::latest_handle()`（含空表与并发写入）及所有句柄 `bound()` 校验；在 `tests/unit/tf_test.cpp` 补充 `InitBus` 绑定 `TransformBus` 句柄测试。
    *   `tests/unit/param_test.cpp`：补充 `ParamRef<T>`（`double`/`int64_t`/`bool`/`std::string` 热更新与并发读写）与 `ParamWatcher`（首次 `true`、无关前缀不变、目标前缀变化、`"ekf"` 不误匹配 `"ekf2.x"`、不存在前缀抛异常）。
    *   `tests/unit/check_application_test.cpp`（或现有 check 单测）+ `tests/compile_fail/check_application_non_component.cpp`：验证 `Initial` 传入 `check_application` 编译通过，传入 `int`/普通 struct 编译失败。
    *   更新 `CHANGELOG.md` 与 `docs/TF.md`（补充 `InitBus` 绑定 `TransformBus` 示例）。
    *   **Rationale**: 全量覆盖新增 API、并发安全、边界条件与文档同步。

### Verification Plan

*   **Compilation/Build**:
    *   `cmake -S . -B cmake-build-debug -DTACT_WITH_TF=ON -DTACT_WITH_YAML=ON -DTACT_BUILD_TESTS=ON && cmake --build cmake-build-debug -j4`
*   **Unit & Compile-Fail Tests**:
    *   `ctest --test-dir cmake-build-debug --output-on-failure`（确保既有全部测试与新增测试 100% 通过）。
*   **Sanitizer Verification**:
    *   使用 ASan / TSan 运行端口并发消费、`latest_handle()` 与 `ParamRef` 并发热调参测试，验证零内存错误与零数据竞争。

--------------------------------------------------------------------------------

*Drafted with EGM*
