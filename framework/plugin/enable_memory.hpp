#ifndef REFACTOR_FRAMEWORK_PLUGIN_ENABLE_MEMORY_HPP
#define REFACTOR_FRAMEWORK_PLUGIN_ENABLE_MEMORY_HPP

#include "framework/memory/memory_bank.hpp"
#include "framework/plugin/scope.hpp"

namespace refactor
{

/// 本组件能存数据。Memory 不是独立组件，而是本能力产生的功能。
///
/// `Global`：App 层全局槽（`memory<Type, Topic>()`）。
/// `Local`：Module 层模块槽（`local<Type, Topic>()`）。
/// 用户组件不写 GlobalMemory / LocalMemory 类型。
///
/// @tparam Scope Global 或 Local
template <typename Scope>
class enable_memory;

template <>
class enable_memory<Global> : public GlobalMemoryBank
{};

template <>
class enable_memory<Local> : public LocalMemoryBank
{};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PLUGIN_ENABLE_MEMORY_HPP
