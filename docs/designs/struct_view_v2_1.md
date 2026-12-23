# StructView v2.1 升级设计（TF 底部横栏、ParamTable 独立格与统一读写箭头）

*   **Author:** lbw
*   **Status:** Proposed
*   **Date:** 2026-12-23

--------------------------------------------------------------------------------

## Overview

本设计升级 TacT v2.1 的静态结构图工具 `StructView`（包含 C++ 侧 `struct_for_view` JSON 导出、`tact/tools/view_struct.py` 绘图器以及 `docs/StructView.md` 规范），使之能够准确、直观地展示 v2.1 引入的新特性：
1. **TF 底部独立横向栏**：将 `tact::tf`（`TransformMemory` 边）从普通 `GlobalBus` 中抽离，作为独立组件区放在结构图最底部、横向排布（展示 `TF1, TF2...`、边名、`Static` / `Dynamic(cap)`），与底部图例无重叠。
2. **`initTransform(...)` 统一绑定与记账**：参照 `initParam(...)` 模式，提供专用函数 `initTransform(...)` 绑定 `TransformBus` 句柄与 `TfView<Graph>`，并自动向 `StructView` 登记读写关系。
3. **`ParamTable` 独立配色格**：在顶部 `GlobalBus` 行内为 `ParamTable` 提供独立橙色参数配色与编号 `P`，不在图上展开细碎键列表。
4. **统一读写方向箭头与 `R / W / RW` 徽章**：将所有 `GlobalBus`（`GlobalRead` / `GlobalWrite` / `GlobalRW`）与 `TransformBus` / `TfView` 的读写权限统一以客户端视角 `R` / `W` / `RW` 徽章和数据流方向箭头呈现。

## The Problem

随着 TacT v2.1 引入编译期坐标系系统 `tact::tf` 以及最小权限句柄的全面推广，现有 `StructView` 暴露出四处明显短板：
1. **TF 槽位与普通 `GlobalBus` 混杂且元数据缺失**：`TransformMemory<Edge>` 通过 `ensure_custom` 挂载在 `GlobalMemoryBank` 中，但 `MemoryBank::Slot` 仅存 `type`/`topic`，导致 `struct_for_view` 把 TF 边当成普通全局总线导出，且丢失 `Static` / `Dynamic` 与 `capacity` 信息。
2. **TF 客户端在结构图中“隐身”**：`InitBus(TransformBus)` 未调用 `note_bus`，`TfView::init(bank)` 也不接收宿主 `IPlugin`，导致图上完全看不到哪些模块在写或读坐标系。
3. **读写方向语义不直观**：现有 `view_struct.py` 以 GSM 为视角标 `IN`/`OUT`（写总线反而标 `IN`），且普通 `Module`/`Device` 的全局总线读写缺少统一的方向箭头；同时 `ParamTable` 与普通 `GlobalBus` 样式混同，辨识度不足。
4. **布局与图例冲突风险**：在 Graphviz `rankdir=LR` 下无法用 `rank=sink` 将 TF 栏放到最底部，需要借助已有的两阶段坐标布线机制（`_wire_layout`）实现无重叠的底部横向排布。

## Goals

*   **顶层独立 `transforms[]` Schema**：在 `struct_for_view` JSON 顶层新增 `transforms[]` 数组，完整导出每条 TF 边的名称、`static`、`capacity` 与读写客户端；旧版 JSON 无 `transforms` 字段时完全向后兼容。
*   **`initTransform(...)` 统一记账**：在 `Module` / `Device` / `Initial` 中提供 `initTransform(...)`，支持 `TransformBus::ReadOnly`、`TransformBus::WriteOnly` 与 `TfView<Graph>`，自动完成绑定并登记 `reads`/`writes`。
*   **底部横向 TF 栏**：`view_struct.py` 在渲染图的最底部（`cluster_0` 内下方、根图图例上方）横向排布所有 TF 边，模块底边连线接入底部通道，无遮挡重叠。
*   **`ParamTable` 独立配色格**：顶部 `GlobalBus` 行中 `ParamTable` 使用独立橙色参数配色与编号 `P`（不展开 per-key `ParamRef`/`ParamWatcher` 列表）。
*   **统一 `R / W / RW` 徽章与数据流箭头**：所有 `GlobalBus` 与 `TransformBus` 均采用客户端视角 `R`/`W`/`RW` 徽章，箭头严格按数据流方向绘制（`W`：Client → Bus，`R`：Bus → Client，`RW`：双向）。
*   **文档与测试同步**：更新 `docs/StructView.md` 规范，并在 `tact/tools/test_view_struct.py` 与 C++ 导出测试中覆盖上述特性。

## Non-Goals

*   不在 `StructView` 中体现 `InPort::peek()` / `consume()`（运行期调用，非静态拓扑）。
*   不在图上展开 `ParamTable` 内部的逐个 `ParamRef` / `ParamWatcher` 键列表。
*   不改变 `LocalBus` 仅在所属 `Module` 内部横排、不画跨组件连线的规范。
*   不引入第三方 Python 依赖（继续保持标准库 + 系统 `dot`）。

## Open Questions

当前无未决问题（所有核心取舍已在 `concepts_brief.md` 阶段确认）。

## Critical User Journeys (CUJs)

### CUJ 1: 自瞄应用使用 `initTransform` 绑定 TF 并导出结构图

*   **Given**: RM 自瞄应用中 `UartModule` 使用 `initTransform(w_gimbal)` 写入动态边 `Odom -> Gimbal`，`ParamsInitial` 使用 `initTransform(w_cam, w_muzzle)` 写入静态外参，`VisionModule` 使用 `initTransform(tf_view)` 读取整张 TF 图。
*   **When**: 应用调用 `struct_for_view()` 导出 JSON，并运行 `view_struct.py` 生成 SVG/PNG 结构图。
*   **Then**: JSON 顶层包含 `transforms[]` 数组，准确记录 3 条边的 `static`/`capacity` 与读写客户端；渲染出的图最底部横向展示 `TF1..TF3`，模块与 TF 栏之间有清晰的 `W`/`R` 方向箭头，且与底部图例无重叠。

### CUJ 2: 顶部 `GlobalBus` 行区分 `ParamTable` 与普通全局总线并展示统一读写箭头

*   **Given**: 应用同时包含 `Parameter`（写 `ParamTopic`）以及多个通过 `InitBus` 持有 `GlobalRead` / `GlobalWrite` / `GlobalRW` 的模块。
*   **When**: 运行 `view_struct.py` 生成结构图。
*   **Then**: 顶部 `GlobalBus` 行中 `ParamTopic` 以独立橙色配色与编号 `P` 突出显示；所有模块对 `GlobalBus` 的访问均以 `R`/`W`/`RW` 徽章和准确的数据流方向箭头呈现。

### CUJ 3: 旧版 JSON 输入向后兼容

*   **Given**: 历史测试夹具或旧版应用导出的 JSON 不包含 `transforms` 字段。
*   **When**: 运行 `view_struct.py` 与 `test_view_struct.py`。
*   **Then**: 正常渲染原有四行布局，自动省略底部 TF 栏，既有回归测试全部通过。

## Technical Plan (Architecture)

```mermaid
flowchart TB
  subgraph CPP["C++ 导出层 (冷路径零热开销)"]
    Slot["MemoryBank::Slot\n+ SlotMeta { kind, is_static, capacity }"]
    InitTf["initTransform(handle_or_view...)\n绑定 GlobalMemoryBank + 登记 IPlugin 读写"]
    Export["struct_for_view()\nmemories[] (普通/Param) + transforms[] (TF 独立数组)"]
    Slot --> Export
    InitTf --> Export
  end

  subgraph PY["view_struct.py 两阶段渲染"]
    Top["顶部 GlobalBus 横格\n普通 G1,G2... + ParamTable 独立橙色格 P"]
    Mid["中间 LR 数据流\n模块卡片统一 R / W / RW 徽章"]
    Bot["底部横向 TF 栏 (_wire_layout 第二阶段定位)\nTF1, TF2... (Static / Dynamic(cap))"]
    Leg["最底部图例 (无重叠)"]
    Top --- Mid --- Bot --- Leg
  end

  Export -->|"JSON"| PY
```

### 1. C++ 槽位元数据与 `initTransform(...)` 记账

*   **`MemoryBank::Slot` 轻量元数据（`tact/core/memory/memory_bank.hpp`）**：
    *   新增 `enum class SlotKind { Standard, Transform };` 与 `struct SlotMeta { SlotKind kind = SlotKind::Standard; bool is_static = false; std::size_t capacity = 0; };`。
    *   `Slot` 持有 `SlotMeta meta{};`；`GlobalMemoryBank::ensure_custom` 接收可选 `SlotMeta meta = {}` 参数。
    *   新增 `each_slot_meta(Fn && fn) const` 遍历接口（保留 `each_slot` 兼容），供 `plugin.hpp` 导出时精准区分普通 `GlobalBus` 与 `TransformMemory`。
*   **`TransformBus` 与 `TfView` 记账协议（`tact/tf/tf_memory.hpp`、`tact/tf/tf_view.hpp`）**：
    *   `TransformMemory<Edge>` 创建时传入 `SlotMeta{SlotKind::Transform, Edge::is_static, Edge::capacity}`。
    *   `TransformBus<Edge>::ReadOnly` 与 `WriteOnly` 实现 `bind_from(GlobalMemoryBank & bank, IPlugin & client)`：完成槽位绑定后，调用 `plugin_detail::note_transform(client, typeid(Edge), is_read, is_write)` 登记客户端读写权限。
    *   `TfView<TfGraph<Edges...>>` 实现 `bind_from(GlobalMemoryBank & bank, IPlugin & client)`：绑定图中所有边的 `ReadOnly` 句柄，并展开 `Edges...` 逐边登记 `is_read = true, is_write = false`。
*   **`initTransform(...)` 专用入口（`tact/core/plugin/enable_bus.hpp`）**：
    *   参照 `initParam(...)`，在 `enable_bus_init<Derived>` 中新增 `initTransform(Handle & slot)` 与可变参重载 `initTransform(First &, Second &, Rest &...)`。
    *   校验 `Derived` 具备 `bus_capability<Global>`，调用 `slot.bind_from(resolve_global_bank(), static_cast<IPlugin &>(self))`。

### 2. `struct_for_view` JSON Schema 演进（顶层独立 `transforms[]`）

*   在 `tact/core/plugin/plugin.hpp` 的 `struct_for_view()` 导出中：
    *   `memories[]` 仅保留普通 `GlobalBus`（含 `ParamTable`）与 `LocalBus` 槽位（跳过 `SlotKind::Transform`）。
    *   顶层新增独立数组 `transforms[]`，仅在存在 TF 槽位时非空（空时可省略或为空数组）：
        ```json
        "transforms": [
          {
            "topic": "DynamicEdge<Odom, Gimbal, 64>",
            "static": false,
            "capacity": 64,
            "clients": [
              { "id": 1, "reads": false, "writes": true },
              { "id": 2, "reads": true, "writes": false }
            ]
          }
        ]
        ```
    *   **向后兼容**：旧版 JSON 缺少 `transforms` 字段时，`view_struct.py` 视为空列表，完全兼容既有单测与历史导出文件。

### 3. `view_struct.py` 渲染升级

*   **顶部 `GlobalBus` 行中的 `ParamTable` 独立配色格**：
    *   识别 `type` 包含 `ParamTable`（或 `topic == "ParamTopic"`）的全局槽位，将其分配编号 `P`（若有多个则 `P1, P2...`），采用参数模块同色系独立配色（边框 `#8B460B`、浅底 `#FFE7C7`），与普通 `G1, G2...`（`#007368`）清晰区分。
*   **统一客户端视角 `R / W / RW` 徽章与数据流方向箭头**：
    *   将 `_bus_flow` 切换为客户端视角：仅写标 `W`（箭头：Client → Bus），仅读标 `R`（箭头：Bus → Client），读写标 `RW`（双向箭头 `dir=both`）。
    *   `Initial` / `Parameter` 的写入保留橙色实线 `#B45309` 以区分初始化期，普通 `Module` / `Device` 的写入使用总线主色实线箭头，读取使用总线主色虚线箭头指向客户端。
*   **底部独立横向 TF 栏（`_wire_layout` 两阶段定位）**：
    *   第一阶段 `dot` 照常以 `rankdir=LR` 完成主数据流排布。
    *   第二阶段 `_wire_layout` 读取 `cluster_0` 的实际包围盒 `bb`：若 `transforms` 非空，在 `cluster_0` 底部下方留出通道间距，横向排布 TF 表格栏（每个槽位标 `TF1, TF2...`、边名、`Static` 或 `Dynamic(64)`，使用独立青紫色/深青色系如 `#0E7490` / `#ECFEFF`）。
    *   为每个读写 TF 的模块（按模块级聚合，同一模块对同一 TF 边只画一条线）从模块底边引出正交折线接入底部 TF 对应槽位，按 `W`/`R`/`RW` 绘制数据流方向箭头，并在模块卡片上以紧凑徽章标出 `W TF1` / `R TF1..TF3`。
    *   同步扩展 `cluster_0` 的 `bb` 底边界，确保根图底部图例（`labelloc=b`）始终位于 TF 栏之下无重叠。
    *   纯 `--format dot` 输出（不经 `_wire_layout`）时，将 TF 栏降级为轻量独立节点附于图内，保证纯 DOT 可读性。

## Alternatives Considered

### Alternative A: 在 Graphviz `rankdir=LR` 中使用 `rank=sink` 放置底部 TF 栏

*   **Pros**: 无需在 `_wire_layout` 第二阶段计算坐标。
*   **Cons**: 在 `rankdir=LR` 布局下，`rank=sink` 会将节点放到**最右侧**而非最底部，无法满足“底部横向排布”要求，且容易与 `cluster_0` 标签和底部图例冲突。
*   **Reason for Rejection**: Rejected by author: 复用 `_wire_layout` 的两阶段坐标布线机制精确定位底部横向 TF 栏。

### Alternative B: 在 `memories[]` 中混用 `kind` 字段而非顶层独立 `transforms[]` 数组

*   **Pros**: 复用现有 `memories[]` 字段结构，JSON 顶层键数量不变。
*   **Cons**: 普通 `GlobalBus` 与 `TransformMemory` 语义和渲染位置完全不同（顶部 vs 底部），混在同一数组中会增加 `view_struct.py` 与下游工具的过滤耦合。
*   **Reason for Rejection**: Rejected by author: 新增顶层独立 `transforms[]` 数组，Schema 层彻底解耦且天然兼容旧版 JSON。

### Alternative C: 复用 `InitBus` 绑定 `TfView` 而非新增 `initTransform(...)`

*   **Pros**: 少一个成员函数名。
*   **Cons**: `TfView` 并非单条总线而是整张坐标系图的查询视图，与 `initParam(params)` 一样提供专用 `initTransform(...)` 语义更清晰，便于统一完成 `TransformBus` 与 `TfView` 的绑定与记账。
*   **Reason for Rejection**: Rejected by author: 新增专用 `initTransform(...)` 函数。

### Alternative D: 保留 GSM 视角 `IN` / `OUT` 徽章

*   **Pros**: 无需改动既有徽章文案。
*   **Cons**: 模块卡片上显示 `IN G1` 实际代表模块在**写**总线，与直觉相反，极易误读为数据流入模块。
*   **Reason for Rejection**: Rejected by author: 统一改为客户端视角 `R` / `W` / `RW` 徽章，配合真实数据流方向箭头。

--------------------------------------------------------------------------------

## Non-Functional Requirements

*   **零热路径开销**：`SlotMeta` 与 `note_transform` 仅在 `init()` 和冷路径 `struct_for_view()` 执行，对 `TransformMemory` 的 1kHz+ 写入与 `<1ms` 查询零影响。
*   **零新增外部依赖**：`view_struct.py` 继续仅使用 Python 标准库与系统 `dot`。
*   **向后兼容**：旧版不含 `transforms` 字段的 JSON 输入可正常渲染，既有回归测试同步适配新徽章/配色约定后全部通过。

--------------------------------------------------------------------------------

## Detailed Implementation Plan

### Target Files to Create/Modify

#### 1. `tact/core/memory/memory_bank.hpp` (Modify)
*   **Type / Scope**: C++20 核心头文件（槽位元数据）
*   **Proposed Changes**:
    *   新增 `SlotKind { Standard, Transform }` 与 `SlotMeta { SlotKind kind = SlotKind::Standard; bool is_static = false; std::size_t capacity = 0; }`。
    *   在 `MemoryBank::Slot` 中增加 `SlotMeta meta{};`；`ensure` 与 `GlobalMemoryBank::ensure_custom` 接收可选 `SlotMeta meta = {}`。
    *   新增 `each_slot_meta(Fn && fn) const` 遍历 `(type, topic, meta)`。
    *   **Rationale**: 在冷路径记录 TF 边元数据，供 `struct_for_view()` 区分普通总线与 TF 边。

#### 2. `tact/core/plugin/plugin.hpp` 与 `tact/core/plugin/enable_bus.hpp` (Modify)
*   **Type / Scope**: C++20 核心头文件（StructView 记账与 `initTransform`）
*   **Proposed Changes**:
    *   `plugin.hpp`：新增 `plugin_detail::note_transform(IPlugin & client, const std::type_info & topic, bool reads, bool writes)` 记录 TF 读写客户端；在 `struct_for_view()` 中通过 `each_slot_meta` 跳过 `memories[]` 中的 `SlotKind::Transform` 槽位，并在顶层 JSON 输出独立数组 `transforms[]`（含 `topic`、`static`、`capacity`、`clients`）。
    *   `enable_bus.hpp`：在 `enable_bus_init<Derived>` 中新增 `initTransform(Handle & slot)` 与可变参重载 `initTransform(First &, Second &, Rest &...)`，调用 `slot.bind_from(resolve_global_bank(), static_cast<IPlugin &>(self))`。
    *   **Rationale**: 提供与 `initParam` 一致的 `initTransform` 入口并完整导出顶层 `transforms[]`。

#### 3. `tact/tf/tf_memory.hpp` 与 `tact/tf/tf_view.hpp` (Modify)
*   **Type / Scope**: C++20 TF 头文件（绑定与记账协议）
*   **Proposed Changes**:
    *   `tf_memory.hpp`：创建 `TransformMemory<Edge>` 时传入 `SlotMeta{SlotKind::Transform, Edge::is_static, Edge::capacity}`；为 `TransformBus<Edge>::ReadOnly` 与 `WriteOnly` 新增 `bind_from(GlobalMemoryBank & bank, IPlugin & client)` 重载（完成绑定并调用 `note_transform`）。
    *   `tf_view.hpp`：为 `TfView<TfGraph<Edges...>>` 新增 `bind_from(GlobalMemoryBank & bank, IPlugin & client)`，绑定全部边并对每个 `Edges...` 调用 `note_transform(client, typeid(Edges), true, false)`。
    *   **Rationale**: 使 `initTransform` 统一支持 `TransformBus` 与 `TfView` 并自动完成 StructView 记账。

#### 4. `tact/tools/view_struct.py` (Modify)
*   **Type / Scope**: Python 绘图器
*   **Proposed Changes**:
    *   解析顶层 `transforms[]`（缺省视为空列表，保持向后兼容）。
    *   顶部 `GlobalBus` 行中识别 `ParamTable` / `ParamTopic` 槽位，赋予编号 `P` 与橙色独立配色（`#8B460B` / `#FFE7C7`）。
    *   将 `_bus_flow` 与模块总线徽章统一切换为客户端视角 `R` / `W` / `RW`，按真实数据流方向绘制箭头（`W`: Client → Bus，`R`: Bus → Client，`RW`: 双向）。
    *   在 `_wire_layout` 第二阶段中，当 `transforms` 非空时于 `cluster_0` 底部下方横向排布 TF 栏（`TF1, TF2...`、边名、`Static` / `Dynamic(cap)`），绘制模块到底部 TF 槽位的读写方向箭头，并扩展 `cluster_0` 底边界防止与底部图例重叠；纯 `--format dot` 提供轻量锚点降级。
    *   **Rationale**: 实现 v2.1 全部视觉升级且不破坏既有布局与向后兼容。

#### 5. `docs/StructView.md`、`docs/TF.md`、`tact/tools/test_view_struct.py` 与 C++ 测试 (Modify)
*   **Type / Scope**: 规范文档与单元/集成测试
*   **Proposed Changes**:
    *   更新 `docs/StructView.md`：记录顶部 `ParamTable` 独立格 `P`、统一 `R`/`W`/`RW` 徽章与数据流箭头、以及底部横向 TF 栏规范与 `transforms[]` JSON 结构。
    *   更新 `docs/TF.md`：补充 `initTransform(...)` 用法示例。
    *   更新 `tact/tools/test_view_struct.py`：新增 `transforms[]` 底部横向 TF 栏、`ParamTable` 独立格 `P`、`R`/`W`/`RW` 徽章与箭头方向测试，并验证旧版无 `transforms` JSON 回归通过。
    *   在 `tests/unit/v2_1_improvements_test.cpp` 中补充 `initTransform` 与 `struct_for_view()` 导出 `transforms[]` 的 C++ 单元测试。
    *   **Rationale**: 保证 C++ 导出、Python 绘图与文档规范三者一致。

### Verification Plan

*   **C++ Build & Tests**:
    *   `cmake --build cmake-build-debug --target v2_1_improvements_test tf_test -j4 && ctest --test-dir cmake-build-debug --output-on-failure -R "V21ImprovementsTest|TfTest"`
*   **Python StructView Tests**:
    *   `python3 -m unittest tact/tools/test_view_struct.py`（或 `ctest --test-dir cmake-build-debug --output-on-failure -R "view_struct"`）

--------------------------------------------------------------------------------

*Drafted with EGM*
