#ifndef TACT_COMPONENT_SYSTEM_HPP
#define TACT_COMPONENT_SYSTEM_HPP

#include <tuple>
#include <type_traits>

#include "tact/component/application.hpp"
#include "tact/core/check/check_application.hpp"

namespace tact
{
namespace check_detail
{
// Initial and other portless plugins still participate in the instance check.
template <typename T>
using wiring_entry = std::conditional_t<has_ports_tuple<T>::value,
                                        std::tuple<T>, std::tuple<>>;

template <typename... Wired>
consteval bool check_system_wires(std::tuple<Wired...> *)
{
  return check_application<Wired...>();
}

template <typename Host, typename... Components>
consteval bool check_system()
{
  static_assert(std::is_same_v<typename Host::LayerType, layer::Application>,
                "System 的直接组件必须挂在 Application 上，Process 应由 Module 持有");
  static_assert((std::is_same_v<Host, typename Components::ParentType> && ...),
                "System 的直接组件必须使用相同的 Host");
  static_assert((std::is_base_of_v<IPlugin, Components> && ...),
                "System 只能声明 TacT 组件");
  using Wired = decltype(std::tuple_cat(std::declval<wiring_entry<Components>>()...));
  return check_system_wires(static_cast<Wired *>(nullptr));
}
}  // namespace check_detail

/// 从首个组件推导共同的 Application 宿主。每个直接子实例声明一次。
/// 组件由业务类按依赖顺序构造，声明顺序不影响初始化顺序。
template <typename First, typename... Others>
class System : public First::ParentType
{
  using SystemHost = typename First::ParentType;
  static_assert(check_detail::check_system<SystemHost, First, Others...>());

 public:
  using SystemHost::SystemHost;

 private:
  void validate_assembly() const final
  {
    this->template require_children<First, Others...>();
  }
};
}  // namespace tact

#endif
