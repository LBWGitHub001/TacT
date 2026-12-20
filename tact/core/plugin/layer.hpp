#ifndef TACT_CORE_PLUGIN_LAYER_HPP
#define TACT_CORE_PLUGIN_LAYER_HPP

namespace tact
{

/// 组件链顶的上层哨兵。不是组件，没有实例。Application 的 ParentType。
struct Highest
{};

namespace layer
{

/// App 层级标签。
struct Application
{};

/// Module 层级标签。
struct Module
{};

/// Process 层级标签。只挂 Module，无 Port、无 Trigger、无线程。
struct Process
{};

/// 一次性准备层级。无 Port、无 Trigger、不占线程。只在 `init()` 跑一次。
/// 统筹公用、不好收进某一个 Module 的东西（共享初值、共享槽）。
struct Initial
{};

/// 端口合并 / 分发层级。有 Port，无 Trigger、不占线程。
struct Router
{};

/// 带 Port / Bus / Memory。无 Trigger、无 enable_thread。框架不创建、不 join。
struct Device
{};

}  // namespace layer

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_LAYER_HPP
