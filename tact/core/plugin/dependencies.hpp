#ifndef TACT_CORE_PLUGIN_DEPENDENCIES_HPP
#define TACT_CORE_PLUGIN_DEPENDENCIES_HPP

#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

#include "tact/core/check/check_module.hpp"
#include "tact/core/plugin/enable_port.hpp"

namespace tact
{
template <typename First, typename... Others>
class System;

/// 直接组件依赖。只控制构造与初始化顺序，不创建端口或触发事件。
template <typename... Components>
struct Depends {};

namespace system_detail
{
template <typename T>
struct Entry
{
  using ports = std::tuple<T>;
  using dependencies = std::tuple<>;
};

template <typename... D>
struct Entry<Depends<D...>>
{
  using ports = std::tuple<>;
  using dependencies = std::tuple<D...>;
};

template <typename T, typename... Types>
inline constexpr std::size_t count = (std::size_t{0} + ... + std::is_same_v<T, Types>);

template <typename... Types>
inline constexpr bool unique = ((count<Types, Types...> == 1) && ...);

template <typename Tuple>
class Access;

template <typename... D>
class Access<std::tuple<D...>>
{
  static_assert(unique<D...>, "Depends 中不能重复声明同一类型");
  std::tuple<D *...> dependencies_{};

 public:
  using ComponentDependencies = std::tuple<D...>;

  template <typename T>
  T & getComponent()
  {
    if constexpr (count<T, D...> == 1) {
      auto * target = std::get<T *>(dependencies_);
      if (!target) throw std::logic_error("依赖尚未绑定，请在 init 或 run 中访问组件");
      return *target;
    } else {
      static_assert(count<T, D...> == 1, "getComponent<T> 需要先声明 Depends<T>");
    }
  }

  template <typename T>
  const T & getComponent() const
  {
    return const_cast<Access *>(this)->template getComponent<T>();
  }

 private:
  template <typename First, typename... Others>
  friend class tact::System;

  template <typename Owner>
  void bind_dependencies(Owner & owner)
  {
    dependencies_ = std::tuple<D *...>{&owner.template getComponent<D>()...};
  }
};

template <typename... Entries>
using ModuleAccess = Access<decltype(std::tuple_cat(
  std::declval<typename Entry<Entries>::dependencies>()...))>;

template <typename Tuple>
struct PortList;

template <typename... P>
struct PortList<std::tuple<P...>>
{
  using Port = enable_port<P...>;

  template <typename Trigger>
  static constexpr bool check() { return check_detail::module_pack_ok<Trigger, P...>(); }

  template <typename Topic>
  static constexpr bool has_input() { return check_detail::has_in_topic<Topic, P...>(); }
};

template <typename... Entries>
using ModulePorts = PortList<decltype(std::tuple_cat(
  std::declval<typename Entry<Entries>::ports>()...))>;
}  // namespace system_detail
}  // namespace tact

#endif
