#ifndef REFACTOR_FRAMEWORK_PLUGIN_SCOPE_HPP
#define REFACTOR_FRAMEWORK_PLUGIN_SCOPE_HPP

namespace refactor
{

/// 全局作用域：App 层 enable_memory / enable_bus。
struct Global
{};

/// 模块作用域：Module 层 enable_memory；Module 与 Stage 的 enable_bus<Local>。
struct Local
{};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PLUGIN_SCOPE_HPP
