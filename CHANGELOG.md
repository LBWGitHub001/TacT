# Changelog

## Unreleased · 2.1.0

### Added

- 新增编译期坐标系管理系统 `tact::tf`（CMake 选项 `TACT_WITH_TF`，目标 `tact::tf`，依赖 Eigen3）：
  - `TfGraph<Edges...>` 在 C++20 `consteval` 中禁止自环、重复边、环路与多径歧义，并预计算唯一路径；
  - `TransformMemory<Edge>` 独立挂载于 `GlobalMemoryBank`（`ensure_custom`），动态边采用定长环形缓冲区（默认 64 条）按值读写与锁外 lerp+SLERP 插值，静态边无锁一次性发布，热路径零堆分配；
  - `TfView<Graph>` 支持调用端懒求解多跳复合与自动求逆，严格禁止外推并显式区分 `NotInitialized` / `TooOld` / `TooNew`；
  - 新增 `docs/TF.md` 与单元、并发延迟及 5 个编译期失败契约测试。
- `InPort` 与 `enable_port` 新增显式 `peek()`/`peek_handle()`（保持最新值）与 `consume()`/`consume_handle()`（按 generation 消费一次），保留 `get()` 兼容及 `RequestPort::take()` 的 `E1011` 保护。
- `GlobalBus` / `GlobalRead` / `GlobalRW` 新增 `latest_handle()`；所有总线句柄补齐 `bound()`；`InitBus` 支持直接绑定 `TransformBus` 句柄。
- `ParamTable` / `ParamReader` 新增双模式热调参：`ParamRef<T>`（`ref<T>(key)` 类指针原子句柄，零代码热调参）与 `ParamWatcher`（`watch(prefix)` 按点号前缀局部版本号，安全成组热重载）。
- `check_application` 兼容无 `PortsTuple` 的合法组件（如 `Initial`），同时继续编译期拒绝非 TacT 类型。
- 新增 `StrictOutPort<T, "Name">`（强制要求订阅者，缺端报 `TACT-E1002`）与 `has_subscriber<"Name">()`；默认流式 `OutPort` 放宽为 `1 → 0/1`，无订阅者时启动报 `TACT-W1011`（诊断目录扩展至 69 项）。
- StructView 自动隐藏无连接的端口、残缺 Port 边与无客户端连接的 TF 条目。
- 新增 P1 实时特性：`FixedRateTimer`、`ThreadSpec`、`ListenAny`/`ListenAll`、`ParamSchema` 运行期范围护栏、`Timestamp` 时钟算术原语、`Application::init_topology()` 与 `spin_with_signals()`，并补齐 CMake `install`/`export` 打包支持。

### Changed (Breaking)

- 基础 `GlobalMemory` 移除 `virtual lookup(Timestamp)` 自动插值扩展点与虚析构函数，回归纯精确时间戳匹配语义；需要时序插值的坐标系变换迁移至 `tact::tf`（见 `docs/Migration.md`）。

## Unreleased · 2.0.0

### Added

- 新增项目教程 2.0：12 节主课、8 个选修实验、4 个阶段快照、按现象排错索引，以及五个跨领域系统示例。入口 `docs/api/learn/index.html`。
- Application 自动持有并构造组件，支持直接类型别名和派生 App。新增 `Depends<T...>`、`getComponent<T>()` 与 `componentArgs<T>(...)`。需要手写直接成员的应用改用 `ManualApplication`。

- 开发版的 `System` 已合并到 `Application<...>`。构造时自动解析端口和 Depends，显式依赖优先。教程与系统示例统一使用 Application。

- `Application::init()` 在实际组件树上检查未收到首帧的 Listen 等待环。可用 `initial_event` 声明初始化发送，启动时复核。
- 新增 Timer 周期、线程数、执行耗时、跳帧、可靠交付和停机预算。第 11 课与云台底盘示例演示告警与正常路径。
- Doctor 校验报告来源、逐条结果与正反例，拒绝损坏的快照和拓扑。新增 `init_memory<int, "GimbalYaw">(8)`。

- 统一诊断编号 `TACT-E1001`–`TACT-E6001`、`TACT-W1001`–`TACT-W2010`；`tact/tools/doctor.py` 可列出并解释编号。
- 可选运行统计 `TACT_RUNTIME_STATS`：按不同发布版本计数消费与跳过。
- Doctor 子命令 `build` / `graph` / `runtime` / `verify`；负向编译只保留单一根因编号。
- 工作线程异常由 `Application::spin` 回收并重抛；封闭 Listen 等待环编译期报 E6001。
- 参数错误恢复 `std::runtime_error`，空槽 `value()` 不再误用 E4007。
- 公共版本查询：`tact/version.hpp` 中的 `tact::version::major` / `minor` / `patch` / `string` 与 `at_least`。
- 字面量 Topic 端口：`InPort<T, "Name">`、`OutPort`、`RequestPort`、`ResponsePort`。
- 输入触发别名 `Listen<"Name">`，信号别名 `Signal`。
- 总线句柄别名 `GlobalRead` / `GlobalWrite` / `GlobalRW`、`LocalRead` / `LocalWrite` / `LocalRW`。
- `InitBus(...)` 按句柄作用域绑定一个或多个槽；支持混合全局与局部句柄。
- YAML 参数读取器 `ParamReader` 与 `initParam(params)`；`get<T>`、`get_or` 与快照 `value()`。
- `docs/Migration.md`、`docs/Versioning.md`。

### Changed

- 项目版本由 CMake `0.1.0` 调整为 `2.0.0`，并与 `tact/version.hpp` 交叉校验。
- 普通非模板业务类可直接调用 `get` / `send` / `deliver` / `take` / `InitBus`。
- `DataFanout`、`DataSelector`、`Server` 的 Topic 参数改为编译期字符串。
- Apple Clang 下 `Topic<FixedString{...}>` 的可读名称还原为 `tact::Topic<"Name">`。
- 35 节示例与测试迁移到 2.0 接口。

### Breaking Changes

- 公共端口不再接受自定义标签类型作为第二模板参数；请改用字符串，或内部 `TypedInPort` 等实现类型。
- `InputTrigger<Topic<"X">>` 的推荐写法改为 `Listen<"X">`。
- `CREATE_GLOBAL_BUS` / `CREATE_LOCAL_BUS` 已删除，改为 `InitBus`。
- `get<TopicType>()` 仍可用于内部类型 Topic；业务代码应使用 `get<"Name">()`。

### Removed

- 业务侧 `CREATE_GLOBAL_BUS`、`CREATE_LOCAL_BUS` 宏。
- 原 37 节 Tutorial 页面与 `examples/{beginner,intermediate,advanced,systems,debugging}` 示例；教程入口改为 learn。

### Documentation

- 新增 [2.0 诊断与错误码设计规范](docs/Diagnostics.md)，列出错误与告警编号、检查时机和排查方法。

- 补充迁移指南与版本规则。教程 HTML 以示例源码为唯一来源同步。
