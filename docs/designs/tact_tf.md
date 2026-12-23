# 基于 GSM 的编译期坐标系管理系统（TacT TF）

*   **Author:** lbw
*   **Status:** Proposed
*   **Date:** 2026-12-23

--------------------------------------------------------------------------------

## Overview

本设计为 TacT 框架新增一套基于 GSM（Global Shared Memory，`MemoryBank`）与 Eigen 的编译期坐标系管理系统（`tact::tf`），面向 RoboMaster（RM）机载视觉自瞄等高实时性场景。

系统将机器人坐标系拓扑固定在编译期，利用 C++20 编译期校验禁止环路与多径歧义，通过独立挂载在 `MemoryBank` 上的专用 `TransformMemory` 总线管理静态外参与 1kHz+ 动态位姿，在调用端按需懒计算多跳变换与自动求逆，并保证热路径零堆分配、按值读写消除指针失效风险以及低于 1ms 的查询延迟。同时，基础 `GlobalMemory` 将移除自动插值职责，回归纯精确时间戳匹配语义。

## The Problem

在当前的 RM 自瞄工程（例如 `auto_aim_debug_mpc`）中，坐标系变换依赖开发者人工管理：
1. **链路易错且难以维护**：识别模块需要将目标从 `camera` 转换到 `odom` 进行滤波预测，规划与弹道解算模块又需要将预测结果从 `odom` 转换到 `muzzle`。开发者必须手动维护外参矩阵、手写变换链乘法与求逆顺序，一旦坐标系定义或方向调整，极易引入隐蔽的符号或左右乘错误。
2. **时间对齐与高实时性矛盾**：IMU 写入频率达到 1kHz 以上，而相机曝光、图像传输与推理存在约 10ms~25ms 的延迟。人工缓存历史姿态并做时间戳插值样板代码多；若直接照搬 ROS2 `tf2` 的运行期字符串查表与动态图构建，则会引入不必要的运行期开销和动态错误。
3. **现有 GSM 机制不适合高频时序插值**：基础 `GlobalMemory` 通过 `DataHandle<T>`（`std::shared_ptr`）存储，每次写入或插值都会产生堆分配与原子引用计数开销；`GlobalBus::latest()` 虽通过 `ReaderPins` 规避了跨线程并发淘汰悬垂，但仍存在线程局部 pin 开销与同线程重入失效问题（背景见 [tact_improvements_from_auto_aim.md](file:///Users/lbw/Project/RM2027/TacT/tact_improvements_from_auto_aim.md)）；此外，将插值职责通过虚函数耦合在基础 GSM 中增加了接口复杂度。

**解决思路**：在 TacT 中新增独立可选模块 `tact::tf`，将 `TransformMemory` 直接挂载在 `MemoryBank` 上（不继承 `GlobalMemory` 的 `vector`/`DataHandle` 存储），将拓扑合法性检查前移至编译期，在运行期通过定长环形缓冲区按值读写实现零堆分配的 `tf2` 风格插值与调用端懒求解，彻底替代人工坐标系管理。

## Goals

*   **编译期拓扑安全**：在编译期验证坐标系拓扑无环、无多径（任意两帧之间至多一条简单路径），非法拓扑、未注册帧或未连通查询在编译期直接报错。
*   **静态与动态变换分离**：支持静态外参（单份无锁读取，对任意时间戳有效）与动态位姿（1kHz+ 写入，默认 64 条样本的可配置历史窗口，覆盖 32ms 以上自瞄延迟）。
*   **精确插值与严格禁止外推**：动态边采用 `tf2` 风格插值（平移线性插值 + 旋转 SLERP），严格禁止外推，并通过明确的错误状态区分 `NotInitialized`、`TooOld`、`TooNew`。
*   **调用端懒求解与自动求逆**：支持单路径多跳变换与自动求逆，所有复合与求逆均在调用端按需懒计算，无需在 GSM 中重复发布逆向边。
*   **高实时性与内存安全**：热路径（写入、查询、插值、多跳复合）零堆分配；按值读写彻底消除指针失效风险；单次多跳查询延迟低于 1ms；原生支持 `WriteOnly` / `ReadOnly` 最小权限句柄。
*   **职责清晰与零核心依赖污染**：基础 GSM 移除自动插值功能；Eigen 依赖完全隔离在 CMake 可选目标 `tact::tf`（`TACT_WITH_TF`）中，不污染核心 `tact::tact`。
*   **文档与升级完备**：同步补全 TF 使用文档，并在版本升级文档（`docs/Migration.md`、`CHANGELOG.md`）与版本号声明中记录基础 GSM 移除自动插值的迁移路径。

## Non-Goals

*   不支持运行期动态注册、删除或修改坐标系拓扑。
*   不支持时间戳外推（早于最旧样本或晚于最新样本均直接返回错误）。
*   不支持跨进程或网络化的 TF 广播（TacT 为单进程计算框架）。
*   不将 Eigen 设为 `tact::tact` 核心库的强制依赖。
*   不在本次设计中顺带实现 `tact_improvements_from_auto_aim.md` 中与 TF 无关的其他核心改造（如 `InPort` 的 `take`/`peek` 语义、`ParamTable` 变更订阅、`check_application` 全量组件覆盖）。

## Open Questions

当前无未决问题。

## Critical User Journeys (CUJs)

### CUJ 1: 声明机器人坐标系拓扑并在编译期捕获多径错误

*   **Given**: 开发者在 RM 自瞄应用中定义了 `Odom`、`Gimbal`、`Camera`、`Muzzle` 四个坐标系类型，并配置了动态边 `Odom -> Gimbal` 与静态边 `Gimbal -> Camera`、`Gimbal -> Muzzle`。
*   **When**: 开发者误添加了一条额外的边 `Odom -> Camera`（形成 `Odom -> Gimbal -> Camera` 与 `Odom -> Camera` 的多径/环路）并编译工程。
*   **Then**: 编译器在编译期通过 `static_assert` 直接失败，并输出明确指出存在环路或多径的错误信息，阻止非法拓扑进入运行期。

### CUJ 2: 1kHz+ IMU 写入与自瞄双向多跳懒查询

*   **Given**: `UartModule` 持有 `Odom -> Gimbal` 动态边的 `WriteOnly` 句柄，以 1kHz+ 频率持续写入带时间戳的云台姿态 $T_{\text{Odom} \leftarrow \text{Gimbal}}$；初始化模块已写入 `Gimbal -> Camera` 与 `Gimbal -> Muzzle` 静态外参。
*   **When**: 视觉识别模块在约 10ms 推理完成后，使用图像曝光时间戳 `t_img` 查询 `lookup<Camera, Odom>(t_img)`（获取 $T_{\text{Odom} \leftarrow \text{Camera}}$）；随后规划模块查询 `lookup<Odom, Muzzle>(t)`（获取 $T_{\text{Muzzle} \leftarrow \text{Odom}}$）。
*   **Then**: 两次查询均在 1ms 内完成且热路径无堆分配；动态边按 `t_img` 完成线性+SLERP 插值，静态边无锁返回常驻外参；逆向边在调用端按需自动求逆并按确定顺序复合返回准确变换。

### CUJ 3: 时间戳越界（禁止外推）与未初始化时的确定性诊断

*   **Given**: 动态边 `Odom -> Gimbal` 缓冲区中仅包含 `[t0, t1]` 时间范围内的样本，或尚未收到第一帧 IMU 数据。
*   **When**: 调用方传入未初始化前的查询、早于 `t0` 的过期时间戳，或晚于 `t1` 的超前时间戳（例如相机曝光时间略领先于最新到达的 IMU 包）。
*   **Then**: 系统不执行外推、不崩溃、不返回悬垂指针，而是分别返回 `NotInitialized`、`TooOld`、`TooNew` 状态码，便于调用方决定丢帧、等待或上报告警。

## Technical Plan (Architecture)

### 1. 整体分层与组件关系

`tact::tf` 作为独立可选模块（CMake 目标 `tact::tf`）直接复用 TacT 现有 `MemoryBank::ensure` 进行生命周期管理，**不继承 `GlobalMemory` / `GlobalBus`**，从而彻底避免 `GlobalMemory` 的构造期堆分配、未使用的 `samples_` 与 `GlobalBus` 双存储脑裂以及向下转换的 ODR/UB 风险。基础 `GlobalMemory` 同步移除虚函数 `lookup()` 自动插值扩展点，回归纯精确时间戳匹配。

```mermaid
flowchart LR
  subgraph CompileTime["编译期拓扑校验 (C++20 consteval, 零 Eigen 依赖)"]
    Edges["Edge<Parent, Child, Kind, Cap>..."]
    Validator["consteval 无环/无多径校验 + 唯一路径求解"]
    Edges --> Validator
  end

  subgraph Bank["GlobalMemoryBank (复用 MemoryBank::ensure)"]
    BaseGSM["GlobalMemory<T, Topic>\n(纯精确匹配, 移除虚插值)"]
    TfMem["TransformMemory<Edge>\n(独立挂载, 定长环形缓冲/无锁单槽, 零堆分配)"]
  end

  Writer["写端模块 (UartModule / Initial)\n持有 TransformBus<Edge>::WriteOnly"] -->|"put(t, tf) / set(tf)\n1kHz+ 按值写入"| TfMem
  TfMem -->|"lookup(t) / latest()\n按值返回 LookupResult"| TfView["调用端 TfView<Graph>\ninit(app) 绑定各边 ReadOnly 句柄"]
  Validator -. "编译期唯一路径 (含正/逆标记)" .-> TfView
  TfView -->|"懒求解多跳复合 + 懒求逆\n(lerp + SLERP, 禁止外推)"| Caller["读端模块 (Vision / Planner)\nLookupResult"]
```

### 2. 基础 GSM 职责收敛（Breaking Change）

*   **修改 `tact/memory/global_memory.hpp` 与 `tact/core/memory/bus.hpp`**：
    *   移除 `GlobalMemory::lookup(Timestamp t)` 的 `virtual` 修饰与 `virtual ~GlobalMemory()`（`MemoryBank::ensure` 按具体类型 `Mem*` 析构，无需多态析构），使基础 `GlobalMemory` 成为纯精确时间戳匹配存储。
    *   更新 `GlobalBus::at(Timestamp t)` 注释，明确基础 GSM 不再承担自动插值职责。
    *   在 `GlobalMemoryBank`（及 `Application`）上新增 `transform_memory<Edge>()` 入口（底层调用 `MemoryBank::ensure<TransformMemory<Edge>, Transform, Edge>()`），直接返回 `TransformMemory<Edge> &`，无需经过 `GlobalBus` 向下转换。

### 3. 坐标系数学约定与核心数据结构（零堆分配 + Eigen）

*   **数学方向约定（与 ROS2 `tf2` 语义一致）**：
    *   每条声明边 `Edge<Parent, Child>` 存储 $T_{\text{Parent} \leftarrow \text{Child}}$，表示 **Child 坐标系在 Parent 坐标系下的位姿**，将 Child 系下的点变换至 Parent 系：
        $$p_{\text{Parent}} = R_{\text{Parent} \leftarrow \text{Child}} \cdot p_{\text{Child}} + t_{\text{Parent} \leftarrow \text{Child}}$$
    *   查询 `lookup<From, To>(t)` 返回 $T_{\text{To} \leftarrow \text{From}}$，直接将 `From` 系下的点变换至 `To` 系：
        $$p_{\text{To}} = T_{\text{To} \leftarrow \text{From}} \cdot p_{\text{From}}$$
    *   **复合与求逆公式**：
        *   `a.compose(b)`（$T_a \cdot T_b$）：$t_{ab} = R_a \cdot t_b + t_a$，$q_{ab} = (q_a \cdot q_b).\text{normalized}()$。
        *   `a.inverse()`（$T_a^{-1}$）：$q_{\text{inv}} = q_a^*$（单位四元数共轭），$t_{\text{inv}} = -(q_{\text{inv}} \cdot t_a)$。
    *   **两跳校验示例**：
        *   `lookup<Camera, Odom>(t)`（路径 `Camera -> Gimbal -> Odom`，两跳均沿 `Child -> Parent` 正向取边）：
            $$T_{\text{Odom} \leftarrow \text{Camera}} = T_{\text{Odom} \leftarrow \text{Gimbal}} \cdot T_{\text{Gimbal} \leftarrow \text{Camera}}$$
        *   `lookup<Odom, Muzzle>(t)`（路径 `Odom -> Gimbal -> Muzzle`，两跳均沿 `Parent -> Child` 懒求逆）：
            $$T_{\text{Muzzle} \leftarrow \text{Odom}} = T_{\text{Gimbal} \leftarrow \text{Muzzle}}^{-1} \cdot T_{\text{Odom} \leftarrow \text{Gimbal}}^{-1}$$
*   **`tact::tf::Transform`（64 字节，16 字节 SIMD 对齐，无内部填充）**：
    *   成员顺序：`Eigen::Quaterniond rotation`（32B，16B 对齐，默认单位四元数）在前，`Eigen::Vector3d translation`（24B，默认零向量）在后。
    *   构造与写入时对 `rotation` 执行归一化（若范数接近 0 则回退为单位四元数），确保 `slerp` 与共轭求逆的数值安全；`interpolate(a, b, alpha)` 执行平移 `lerp` + Eigen 内置 `slerp`（已处理 `dot < 0` 最短路径）。
    *   提供 `identity()`、`to_isometry()` / `from_isometry(const Eigen::Isometry3d &)`。
*   **`tact::tf::TfStatus` 与 `tact::tf::LookupResult`**：
    *   `enum class TfStatus { Ok, NotInitialized, TooOld, TooNew };`
    *   `struct LookupResult { TfStatus status; Transform value; explicit operator bool() const; };`
    *   全程按值返回，零堆分配、无裸指针、无异常抛出。

### 4. `TransformMemory` 与最小权限句柄

*   **边类型声明**（位于零 Eigen 依赖的 `tf_graph.hpp`）：
    *   坐标系帧为轻量空标签类型（如 `struct Odom {}; struct Gimbal {};`）。
    *   `StaticEdge<Parent, Child>` 与 `DynamicEdge<Parent, Child, std::size_t Capacity = 64>`（强制 `static_assert(Capacity >= 1)`）。
*   **`TransformMemory<Edge>`（独立挂载于 `MemoryBank`）**：
    *   **动态边存储**：固定大小环形缓冲区 `std::array<StampedSample, Capacity>`，受短锁 `std::mutex` 保护。
        *   `bool put(Timestamp t, const Transform & tf)`：`O(1)` 环形写入，零堆分配；若 `t < last_t_` 拒绝乱序旧包并返回 `false`（便于调用方监控时钟抖动），若 `t == last_t_` 覆盖最新槽位并返回 `true`。
        *   `LookupResult lookup(Timestamp t) const`：持短锁检查空表（`NotInitialized`）与首尾边界（`t < oldest` 返回 `TooOld`，`t > newest` 返回 `TooNew`）；二分查找定位相邻两帧 `(s0, s1)`，**按值拷出后立即释放锁**。若 `s0.t == s1.t`（精确命中或单样本）直接返回 `s0.value` 避免除零，否则在锁外执行 `lerp + SLERP`。
        *   `LookupResult latest() const`：持短锁按值拷出最新样本（空表返回 `NotInitialized`）。
    *   **静态边存储**：一次性写入场景下采用无锁发布（`std::atomic<bool>` release/acquire），读路径完全无锁；写入接口为 `void set(const Transform & tf)`，查询接口 `lookup(Timestamp)` 忽略时间戳直接按值返回（未初始化时返回 `NotInitialized`）。
*   **最小权限句柄 `TransformBus<Edge>`**：
    *   `TransformBus<Edge>::WriteOnly`（仅可移动、不可复制，由 `app.transform_memory<Edge>()` 构造）：动态边提供 `put(t, tf)`，静态边提供 `set(tf)`。
    *   `TransformBus<Edge>::ReadOnly`（可复制）：提供 `lookup(t)` 与 `latest()`。

### 5. 编译期拓扑校验与懒求解查询器

*   **`tact::tf::TfGraph<Edges...>`（零 Eigen 依赖，位于 `tact/tf/tf_graph.hpp`）**：
    *   在 `consteval` 中将所有 `Edges...` 涉及的帧类型去重映射为 `0..N-1` 的整数 ID，构建无向邻接表。
    *   **编译期不变量检查**（失败触发可读 `static_assert`）：
        1. 禁止自环（`Parent == Child`）。
        2. 禁止重复声明同一对帧之间的边。
        3. 使用 `consteval` 并查集校验无向底图无环——保证任意两帧之间**至多存在一条简单路径（无多径）**。
    *   **编译期路径求解 `find_path<From, To>()`**：
        *   若 `From` 或 `To` 未在 `Graph` 中注册，触发 `static_assert("Frame is not registered in TfGraph")`。
        *   若 `From == To`，编译期短路返回 0 跳空路径（运行期直接返回 `{TfStatus::Ok, Transform::identity()}`，不访问任何总线）。
        *   否则 `consteval` BFS 计算从 `From` 到 `To` 的唯一路径 `std::array<PathStep, MaxHops>`（每步记录 `edge_index` 与 `bool invert`）；不连通时触发 `static_assert("No path between Source and Target frames")`。
*   **`tact::tf::TfView<Graph>`（调用端视图）**：
    *   在模块 `init()` 阶段通过 `view.init(app)` 一次性从 `Application` 绑定图中各边的 `ReadOnly` 句柄（零运行期查找；说明：小规模 RM 图中绑定全部边会惰性创建图中所有 `TransformMemory` 槽位，属于预期行为）。
    *   `lookup<From, To>(Timestamp t)`：按编译期路径依次读取各边 `lookup(t)`；任一跳返回非 `Ok` 立即短路返回该错误状态；否则按 `step.invert` 在调用端栈上懒求逆并按 $T_{\text{acc}} = T_{\text{step}} \cdot T_{\text{acc}}$ 累乘复合，返回 `LookupResult`。
    *   `latest<From, To>()`：对静态边取单槽、对动态边取 `latest()` 并懒复合（文档注明多动态边 `latest` 存在跨边时间偏移，精确对齐应使用 `lookup(t)`）。

### 6. CMake 集成与文档结构

*   **CMake**：在 `CMakeLists.txt` 中新增 `option(TACT_WITH_TF "Enable compile-time TF system (needs Eigen3)" OFF)`（默认 `OFF` 以保证未安装 Eigen3 的环境零依赖开箱编译；开启 `TACT_WITH_TF=ON` 时执行 `find_package(Eigen3 REQUIRED)` 并创建 `INTERFACE` 目标 `tact::tf`，链接 `tact` 与 `Eigen3::Eigen` 并定义 `TACT_WITH_TF=1`）。
*   **目录布局**：新增 `tact/tf/` 目录（`tf_graph.hpp`、`transform.hpp`、`tf_memory.hpp`、`tf_view.hpp`、`tf.hpp`），不纳入默认 `tact/tact.hpp`；其中 `tf_graph.hpp` 保持零 Eigen 依赖。

## Alternatives Considered

### Alternative A: 单一全局 `TfBuffer` 存储所有边

*   **Pros**: 只需注册一个总线，跨多条动态边做 `latest()` 查询时可以在同一把锁内拿到近似原子快照。
*   **Cons**: 所有传感器写入线程竞争同一把全局互斥锁；破坏了 TacT 按 Topic 分配 `WriteOnly` 单写者的架构约束。
*   **Reason for Rejection**: Rejected by author: 每条边独立对应一个 `TransformMemory` 总线更符合 TacT 的 Topic 所有权模型，且按时间戳 `t` 插值时多边本来就独立对齐，无需全局单锁。

### Alternative B: `TransformMemory` 继承 `GlobalMemory` 或沿用 `DataHandle<T>`（`std::shared_ptr`）

*   **Pros**: 可直接复用 `GlobalMemoryBank::memory()` 与 `GlobalBus` 接口。
*   **Cons**: `GlobalMemory` 构造期强制堆分配 `samples_`，且非虚的 `GlobalBus::put/at/latest` 直接读写 `samples_` 会导致双存储脑裂与向下转换 ODR/UB 隐患；同时 `DataHandle<T>` 每次写入与插值都会触发堆分配。
*   **Reason for Rejection**: Rejected by author: 明确要求零堆分配并移除基础 GSM 的自动插值职责，采用独立挂载 `MemoryBank` 的方案（方案 A）彻底消除脑裂与冗余状态。

### Alternative C: 严格单向查询、不支持自动求逆

*   **Pros**: 语义极简，无向图无需检测反向环路，调用端无需处理求逆逻辑。
*   **Cons**: RM 自瞄同时需要 `camera -> odom` 与 `odom -> muzzle`，若不支持自动求逆，业务方必须手动重复发布逆向边或在调用端拆链求逆，未能解决人工管理易出错的痛点。
*   **Reason for Rejection**: Rejected by author: 改为支持自动求逆，采用调用端懒求解方式，既保持单一数据源又避免写端冗余计算。

### Alternative D: 使用纯模板递归元编程（TMP）而非 C++20 `consteval` 做图校验

*   **Pros**: 可在更早的 C++ 标准下实现。
*   **Cons**: 模板实例化深度大、编译耗时长；环路或多径报错信息难以阅读。
*   **Reason for Rejection**: Rejected by author: TacT 已要求 C++20，`consteval` 邻接表校验编译更快，且能直接给出可读的 `static_assert` 诊断信息。

### Alternative E: 直接以 `Eigen::Isometry3d` 作为存储载荷

*   **Pros**: 调用方若直接需要齐次变换矩阵，省去一次转换。
*   **Cons**: `Eigen::Isometry3d` 存储 4x4 矩阵（128 字节），每次 SLERP 插值都需要从 3x3 旋转矩阵反复提取四元数，增加计算开销且占用双倍缓存空间。
*   **Reason for Rejection**: Rejected by author: 采用 `{Eigen::Quaterniond, Eigen::Vector3d}`（64 字节）作为规范载荷直接做 lerp + SLERP，按需提供 `.to_isometry()` 转换。

--------------------------------------------------------------------------------

## Non-Functional Requirements

*   **性能与延迟**：
    *   动态边支持 `>= 1kHz` 持续写入，单次 `put()` 为 `O(1)` 环形槽位覆盖，无内存分配、无容器元素搬移；静态边读路径完全无锁。
    *   3~5 跳多跳查询（含二分查找、lerp + SLERP 插值、懒求逆与复合）在普通 x86/ARM 机载计算平台上目标耗时 `< 10µs`，远低于 `< 1ms` 硬上限（`< 1ms` P99 断言仅在非 ASan/TSan 构建下执行）。
*   **内存与线程安全**：
    *   热路径（`put`、`set`、`lookup`、`latest`）零堆分配；按值拷入/拷出消除 `DataHandle` 堆分配、`ReaderPins` 开销与同线程指针失效风险。
    *   动态边由短锁 `std::mutex` 保护，插值与复合计算全部在锁外完成；需在 ASan 与 TSan 并发压测下零报错通过。
*   **向后兼容与升级迁移**：
    *   基础 `GlobalMemory` 移除 `virtual lookup()` 自动插值属于破坏性变更，需同步更新 `tact/version.hpp`、`CMakeLists.txt` 版本号、`docs/Migration.md` 与 `CHANGELOG.md`，并保持 `TACT_WITH_TF=OFF` 时核心 `tact::tact` 零 Eigen 依赖可正常编译。

--------------------------------------------------------------------------------

## Detailed Implementation Plan

### Target Files to Create/Modify

#### 1. `tact/memory/global_memory.hpp` (Modify)
*   **Type / Scope**: C++20 核心头文件（GSM 实现）
*   **Proposed Changes**:
    *   将 `GlobalMemory::lookup(Timestamp t)` 改为非虚函数（移除 `virtual` 修饰与子类插值注释约定），并移除 `virtual ~GlobalMemory() = default;`（`MemoryBank::ensure` 按具体类型析构，无需虚析构）。
    *   **Rationale**: 将自动插值职责从基础 GSM 中剥离，保持纯精确时间戳匹配语义。

#### 2. `tact/core/memory/bus.hpp` 与 `tact/core/memory/memory_bank.hpp` (Modify)
*   **Type / Scope**: C++20 核心头文件（GlobalBus 与 MemoryBank 接口）
*   **Proposed Changes**:
    *   `bus.hpp`：更新 `GlobalBus::at(Timestamp t)` 注释，明确基础 `GlobalBus` 仅做精确时间戳匹配。
    *   `memory_bank.hpp`：在 `GlobalMemoryBank` 上新增模板方法 `template <typename Mem, typename Type, typename Topic, typename Factory> Mem & ensure_custom(Factory && make)`（或 `transform_memory` 委托入口），供 `tact::tf` 直接复用 `MemoryBank::ensure` 注册独立 `TransformMemory<Edge>` 而不经过 `GlobalBus`。
    *   **Rationale**: 解决 B1 双存储脑裂与向下转换 UB 隐患。

#### 3. `tact/tf/tf_graph.hpp` (Create)
*   **Type / Scope**: C++20 头文件（编译期边声明、拓扑校验与路径规划，**零 Eigen 依赖**）
*   **Proposed Changes**:
    *   定义 `StaticEdge<Parent, Child>` 与 `DynamicEdge<Parent, Child, std::size_t Capacity = 64>`（含 `static_assert(Capacity >= 1)`）。
    *   定义 `tact::tf::TfGraph<Edges...>`，在 `consteval` 中完成：帧类型去重映射为整数 ID、无自环检查、无重复边检查、并查集无环校验（保证无多径歧义），并输出清晰的 `static_assert` 诊断。
    *   提供 `consteval find_path<From, To>()`：校验 `From`/`To` 已注册，`From == To` 返回 0 跳空路径，否则 BFS 计算唯一路径 `std::array<PathStep, MaxHops>`（含 `edge_index` 与 `bool invert`），不连通时触发 `static_assert`。
    *   **Rationale**: 零 Eigen 依赖确保 `tests/compile_fail/tf_*.cpp` 在 `cmake/ExpectCompileFail.cmake` 下直接编译校验，不触发 Eigen 头文件缺失错误（解决 B3）。

#### 4. `tact/tf/transform.hpp` (Create)
*   **Type / Scope**: C++20 头文件（`tact::tf` 基础数学与状态类型）
*   **Proposed Changes**:
    *   定义 `tact::tf::Transform`（64 字节，`Eigen::Quaterniond rotation` 在前、`Eigen::Vector3d translation` 在后）、`identity()`、`compose()`（$T_a \cdot T_b$）、`inverse()`（$T_a^{-1}$）、`interpolate(a, b, alpha)`（平移 lerp + Eigen SLERP）、`to_isometry()` / `from_isometry()`；构造时归一化四元数。
    *   定义 `tact::tf::TfStatus { Ok, NotInitialized, TooOld, TooNew }` 与 `tact::tf::LookupResult { TfStatus status; Transform value; explicit operator bool() const; }`。
    *   **Rationale**: 明确数学方向约定（解决 B2），保证 16B 对齐与数值安全，消除读路径堆分配。

#### 5. `tact/tf/tf_memory.hpp` (Create)
*   **Type / Scope**: C++20 头文件（`TransformMemory` 与最小权限句柄）
*   **Proposed Changes**:
    *   定义 `TransformMemory<Edge>`（独立类，不继承 `GlobalMemory`）：
        *   动态边：定长环形数组 `std::array<StampedSample, Capacity>` + `std::mutex`；提供 `bool put(Timestamp, const Transform &)`（`O(1)` 零堆分配，乱序旧包返回 `false`）、`LookupResult lookup(Timestamp) const`（锁内二分定位并按值拷出，精确命中/`s0.t == s1.t` 直接返回避免除零，否则锁外 lerp+SLERP，严禁外推并区分 `NotInitialized`/`TooOld`/`TooNew`）、`LookupResult latest() const`。
        *   静态边：单槽 `Transform` + `std::atomic<bool>` 无锁一次性发布；提供 `void set(const Transform &)`、`LookupResult lookup(Timestamp) const`（忽略时间戳）、`LookupResult latest() const`。
    *   定义 `TransformBus<Edge>::WriteOnly`（仅可移动）与 `TransformBus<Edge>::ReadOnly`（可复制），以及辅助函数 `transform_bus<Edge>(Application & app)`。
    *   **Rationale**: 零堆分配、静态边无锁读取、无裸指针失效风险、符合最小权限句柄规范。

#### 6. `tact/tf/tf_view.hpp` 与 `tact/tf/tf.hpp` (Create)
*   **Type / Scope**: C++20 头文件（调用端懒求解视图与模块总头）
*   **Proposed Changes**:
    *   `tf_view.hpp` 定义 `tact::tf::TfView<Graph>`：提供 `void init(Application & app)` 绑定各边 `ReadOnly` 句柄；提供 `lookup<From, To>(Timestamp t)` 与 `latest<From, To>()`，`From == To` 零开销返回单位变换，其余按编译期路径逐跳读取、遇非 `Ok` 短路返回、按 `step.invert` 在栈上懒求逆并按 $T_{\text{acc}} = T_{\text{step}} \cdot T_{\text{acc}}$ 累乘复合。
    *   `tf.hpp` 作为 `tact::tf` 用户总头，汇总上述头文件。
    *   **Rationale**: 为业务模块提供类型安全、零堆分配的多跳懒查询入口。

#### 7. `CMakeLists.txt` 与 `tact/version.hpp` (Modify)
*   **Type / Scope**: 构建配置与版本声明
*   **Proposed Changes**:
    *   `CMakeLists.txt`：新增 `option(TACT_WITH_TF "Enable compile-time TF system (needs Eigen3)" OFF)`；启用时 `find_package(Eigen3 REQUIRED)`，创建 `INTERFACE` 目标 `tact_tf` 与别名 `tact::tf`（链接 `tact` 与 `Eigen3::Eigen`，定义 `TACT_WITH_TF=1`）。
    *   同步更新 `CMakeLists.txt` 中 `project(tact VERSION ...)` 与 `tact/version.hpp`（例如 `2.1.0` 或按仓库发布策略对齐），满足 `CMakeLists.txt` 第 4–13 行版本一致性校验。
    *   **Rationale**: 隔离 Eigen 依赖、确保未装 Eigen3 时默认构建不报错，并保持版本声明一致。

#### 8. `tests/unit/tf_test.cpp`、`tests/integration/tf_concurrency_test.cpp`、`tests/compile_fail/tf_*.cpp` (Create) 及 `tests/CMakeLists.txt` (Modify)
*   **Type / Scope**: 单元测试、并发/性能测试与编译失败契约测试
*   **Proposed Changes**:
    *   `tf_test.cpp`：覆盖静态边、动态边精确命中与单样本无除零、lerp+SLERP 插值（含四元数 `dot < 0` 与非单位输入归一化）、同帧 `lookup<F, F>`、多跳正向（`Camera -> Odom`）与懒求逆（`Odom -> Muzzle`）数值校验、`NotInitialized`/`TooOld`/`TooNew` 状态码、乱序 `put` 返回 `false` 与环形覆盖边界。
    *   `tf_concurrency_test.cpp`：1kHz+ 多线程并发写入与高频多跳查询，验证 ASan/TSan 无数据竞争，且在非消毒器构建下验证 P99 查询延迟 `< 1ms`。
    *   `tests/compile_fail/`：新增 `tf_cycle.cpp`、`tf_multipath.cpp`、`tf_disconnected.cpp`、`tf_self_loop.cpp`、`tf_unregistered.cpp`（均仅包含 `tact/tf/tf_graph.hpp`）。
    *   `tests/CMakeLists.txt`：在 `if(TARGET tact::tf)` 下注册单元与并发测试，并注册上述编译失败用例。
    *   **Rationale**: 全面覆盖数学正确性、编译期拓扑契约、并发安全与实时延迟指标。

#### 9. `docs/TF.md` (Create)、`docs/Migration.md`、`CHANGELOG.md`、`README.md` (Modify)
*   **Type / Scope**: 用户文档与版本升级文档
*   **Proposed Changes**:
    *   新建 `docs/TF.md`：说明 `tact::tf` 的数学方向约定、编译期拓扑声明、静/动态边用法、`WriteOnly`/`ReadOnly` 句柄、错误状态处理与 RM 自瞄完整示例。
    *   更新 `docs/Migration.md` 与 `CHANGELOG.md`：记录基础 GSM 移除自动插值功能的破坏性变更、版本号升级说明以及迁移至 `tact::tf` 的对照指南。
    *   更新 `README.md`：补充 `TACT_WITH_TF` 选项、`tact::tf` 目标与 `docs/TF.md` 入口链接。
    *   **Rationale**: 补全使用文档与版本升级文档，降低团队升级成本。

### Verification Plan

*   **Compilation/Build**:
    *   `cmake -S . -B build -DTACT_WITH_TF=ON -DTACT_BUILD_TESTS=ON && cmake --build build`（验证 `tact::tf` 与全量测试编译通过）。
    *   `cmake -S . -B build-no-tf -DTACT_WITH_TF=OFF -DTACT_BUILD_TESTS=ON && cmake --build build-no-tf`（验证关闭 TF 时核心 `tact::tact` 零 Eigen 依赖编译通过）。
*   **Unit & Compile-Fail Tests**:
    *   `ctest --test-dir build --output-on-failure -R "tf_"`（覆盖数学约定、插值精度、懒求逆、错误状态码及 5 个编译期失败契约用例）。
*   **Concurrency & Sanitizer Verification**:
    *   使用 `-DTACT_SANITIZER=address` 与 `-DTACT_SANITIZER=thread` 分别构建并运行 `tf_concurrency_test`，验证 1kHz+ 写入并发下零内存错误与零数据竞争。
*   **Latency Benchmark Check**:
    *   在非消毒器 Release/RelWithDebInfo 构建下运行 `tf_concurrency_test`，统计多跳查询 P99 延迟，确认满足 `< 1ms` 硬指标。

--------------------------------------------------------------------------------

*Drafted with EGM*
