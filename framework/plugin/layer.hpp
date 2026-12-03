#ifndef REFACTOR_FRAMEWORK_PLUGIN_LAYER_HPP
#define REFACTOR_FRAMEWORK_PLUGIN_LAYER_HPP

namespace refactor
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

}  // namespace layer

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PLUGIN_LAYER_HPP
