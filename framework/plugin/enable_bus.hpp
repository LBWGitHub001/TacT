#ifndef REFACTOR_FRAMEWORK_PLUGIN_ENABLE_BUS_HPP
#define REFACTOR_FRAMEWORK_PLUGIN_ENABLE_BUS_HPP

#include <type_traits>
#include <utility>

#include "framework/memory/bus.hpp"
#include "framework/memory/local_bus.hpp"
#include "framework/plugin/scope.hpp"

namespace refactor
{

/// 用于 is_base_of 探测 Bus 能力，不依赖 CRTP Derived。
///
/// @tparam Scope Global 或 Local
template <typename Scope>
struct bus_capability
{};

namespace enable_bus_detail
{

template <typename T>
inline constexpr bool dependent_false_v = false;

template <typename Host, typename Type, typename Topic, typename = void>
struct HasMemory : std::false_type
{};

template <typename Host, typename Type, typename Topic>
struct HasMemory<
  Host,
  Type,
  Topic,
  std::void_t<decltype(std::declval<Host &>().template memory<Type, Topic>())>>
  : std::true_type
{};

template <typename Host, typename Type, typename Topic, typename = void>
struct HasLocal : std::false_type
{};

template <typename Host, typename Type, typename Topic>
struct HasLocal<
  Host,
  Type,
  Topic,
  std::void_t<decltype(std::declval<Host &>().template local<Type, Topic>())>>
  : std::true_type
{};

template <typename Host, typename = void>
struct HasParent : std::false_type
{};

template <typename Host>
struct HasParent<Host, std::void_t<decltype(std::declval<Host &>().parent())>>
  : std::true_type
{};

}  // namespace enable_bus_detail

/// 本组件可访问对应作用域的共享数据（别人或自己 enable_memory 产出的槽）。
///
/// 不持有存储。Create*Bus 是本能力的成员：从 Derived 走到 memory/local，
/// 否则沿 parent() 追溯。
///
/// @tparam Derived 完整组件类型（CRTP）
/// @tparam Scope Global 或 Local
template <typename Derived, typename Scope>
class enable_bus : public bus_capability<Scope>
{};

/// GlobalBus 访问口。第一次申请时在 App 的 enable_memory<Global> 里创建。
template <typename Derived>
class enable_bus<Derived, Global> : public bus_capability<Global>
{
 public:
  /// 取或创建 Type+Topic 的 GlobalBus。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 哪一份量
  /// @return 该 App 上唯一的 GlobalBus
  template <typename Type, typename Topic>
  GlobalBus<Type, Topic> & CreateGlobalBus()
  {
    Derived & self = static_cast<Derived &>(*this);
    if constexpr (enable_bus_detail::HasMemory<Derived, Type, Topic>::value) {
      return self.template memory<Type, Topic>();
    } else if constexpr (enable_bus_detail::HasParent<Derived>::value) {
      return self.parent().template CreateGlobalBus<Type, Topic>();
    } else {
      static_assert(
        enable_bus_detail::dependent_false_v<Derived>,
        "CreateGlobalBus 需要能追溯到 enable_memory<Global>");
      return *static_cast<GlobalBus<Type, Topic> *>(nullptr);
    }
  }
};

/// LocalBus 访问口。第一次申请时在 Module 的 enable_memory<Local> 里创建。
template <typename Derived>
class enable_bus<Derived, Local> : public bus_capability<Local>
{
 public:
  /// 取或创建 Type+Topic 的 LocalBus。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 哪一份量
  /// @return 该 Module 上唯一的 LocalBus
  template <typename Type, typename Topic>
  LocalBus<Type, Topic> & CreateLocalBus()
  {
    Derived & self = static_cast<Derived &>(*this);
    if constexpr (enable_bus_detail::HasLocal<Derived, Type, Topic>::value) {
      return self.template local<Type, Topic>();
    } else if constexpr (enable_bus_detail::HasParent<Derived>::value) {
      return self.parent().template CreateLocalBus<Type, Topic>();
    } else {
      static_assert(
        enable_bus_detail::dependent_false_v<Derived>,
        "CreateLocalBus 需要能追溯到 enable_memory<Local>");
      return *static_cast<LocalBus<Type, Topic> *>(nullptr);
    }
  }
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PLUGIN_ENABLE_BUS_HPP
