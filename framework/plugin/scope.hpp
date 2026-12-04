#ifndef REFACTOR_FRAMEWORK_PLUGIN_SCOPE_HPP
#define REFACTOR_FRAMEWORK_PLUGIN_SCOPE_HPP

namespace ckyf
{

/// 全局作用域：App 层 enable_memory / enable_bus。
struct Global
{};

/// 模块作用域：Module 层 enable_memory；Module 与 Stage 的 enable_bus<Local>。
struct Local
{};

/// 用于 is_base_of 探测 Application 是否带参数表（enable_params），不依赖 yaml-cpp。
struct params_capability
{};

}  // namespace ckyf

#endif  // REFACTOR_FRAMEWORK_PLUGIN_SCOPE_HPP
