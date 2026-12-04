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

/// Stage 层级标签。
struct Stage
{};

/// 参数服务层级。无 Port、无 Trigger、不占线程。
struct Param
{};

/// 端口合并 / 分发层级。有 Port，无 Trigger、不占线程。
struct Router
{};

/// 自持线程源头。有 Port，无 Trigger、无 enable_thread。框架不创建、不 join。
struct Device
{};

}  // namespace layer

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_LAYER_HPP
