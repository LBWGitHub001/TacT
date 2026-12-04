#ifndef TACT_CORE_PLUGIN_SCOPE_HPP
#define TACT_CORE_PLUGIN_SCOPE_HPP

namespace tact
{

/// 全局作用域：App 层 enable_memory / enable_bus。
struct Global
{};

/// 模块作用域：Module 层 enable_memory；Module 与 Process 的 enable_bus<Local>。
struct Local
{};

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_SCOPE_HPP
