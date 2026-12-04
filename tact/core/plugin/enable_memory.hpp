#ifndef TACT_CORE_PLUGIN_ENABLE_MEMORY_HPP
#define TACT_CORE_PLUGIN_ENABLE_MEMORY_HPP

#include "tact/core/memory/memory_bank.hpp"
#include "tact/core/plugin/scope.hpp"

namespace tact
{

/// 本组件能存数据。Memory 不是独立组件，而是本能力产生的功能。
///
/// `Global`：App 层全局槽（`memory<Type, Topic>()`）。
/// `Local`：本组件的局部槽（Module / Device 的 `local<Type, Topic>()`）。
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

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_ENABLE_MEMORY_HPP
