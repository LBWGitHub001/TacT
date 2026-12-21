#ifndef TACT_COMPONENT_SYSTEM_HPP
#define TACT_COMPONENT_SYSTEM_HPP

#include <array>
#include <tuple>
#include "tact/core/plugin/dependencies.hpp"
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
class ManualSystem : public First::ParentType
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

/// 为指定组件提供 Host 参数之后的构造实参。
template <typename T, typename... Args>
struct ComponentArgs
{
  using Target = T;
  std::tuple<Args...> values;
};

template <typename T, typename... Args>
auto componentArgs(Args &&... args)
{
  return ComponentArgs<T, std::decay_t<Args>...>{{std::forward<Args>(args)...}};
}

namespace system_detail
{
template <typename C, typename = void>
struct Dependencies { using type = std::tuple<>; };

template <typename C>
struct Dependencies<C, std::void_t<typename C::ComponentDependencies>>
{
  using type = typename C::ComponentDependencies;
};

template <typename... Components>
struct Order
{
  static constexpr std::size_t n = sizeof...(Components);
  template <typename... D>
  static consteval bool includes(std::tuple<D...> *)
  {
    return ((count<D, Components...> != 0) && ...);
  }

  static constexpr bool complete =
    (includes(static_cast<typename Dependencies<Components>::type *>(nullptr)) && ...);

  template <typename... D>
  static consteval auto edges(std::tuple<D...> *)
  {
    return std::array<bool, n>{(count<Components, D...> != 0)...};
  }

  static consteval auto sort()
  {
    std::array<std::array<bool, n>, n> graph{
      edges(static_cast<typename Dependencies<Components>::type *>(nullptr))...};
    std::array<bool, n> used{};
    std::array<std::size_t, n> order{};
    for (std::size_t i = 0; i < n; ++i) {
      std::size_t next = 0;
      for (; next < n; ++next) {
        if (used[next]) continue;
        bool ready = true;
        for (std::size_t j = 0; j < n; ++j)
          if (graph[next][j] && !used[j]) ready = false;
        if (ready) break;
      }
      if (next == n) {
        order[0] = n;
        break;
      }
      used[next] = true;
      order[i] = next;
    }
    return order;
  }

  static constexpr auto indices = sort();
  static constexpr bool acyclic = indices[0] != n;

  template <std::size_t I>
  using At = std::tuple_element_t<indices[0] == n ? I : indices[I], std::tuple<Components...>>;
};

// Base subobjects are constructed in declaration order and destroyed in reverse.
// Each slot constructs a non-movable component directly in its final location.
template <typename C>
struct Slot
{
  C value;

  template <typename Host>
  static C construct(Host & host)
  {
    constexpr bool valid = std::is_constructible_v<C, Host &>;
    if constexpr (valid) return C(host);
    else static_assert(valid,
                       "[TACT-E3009] 请用 componentArgs<T> 提供组件构造参数");
  }

  template <typename Host, typename First, typename... Rest>
  static C construct(Host & host, First & first, Rest &... rest)
  {
    if constexpr (std::is_same_v<C, typename First::Target>) {
      return std::apply([&](auto &&... args) -> C {
        constexpr bool valid = std::is_constructible_v<C, Host &, decltype(args)...>;
        if constexpr (valid)
          return C(host, std::forward<decltype(args)>(args)...);
        else static_assert(valid,
                           "[TACT-E3009] componentArgs 参数与组件构造函数不匹配");
      }, std::move(first.values));
    } else {
      return construct(host, rest...);
    }
  }

  template <typename Host, typename... Config>
  explicit Slot(Host & host, Config &... config) : value(construct(host, config...)) {}
};

template <typename... C>
struct Storage : Slot<C>...
{
  template <typename Host, typename... Config>
  explicit Storage(Host & host, Config &... config) : Slot<C>(host, config...)... {}
};

template <typename... C, std::size_t... I>
auto ordered_storage(std::index_sequence<I...>)
  -> Storage<typename Order<C...>::template At<I>...>;
}  // namespace system_detail

/// 自动持有直接组件。可直接实例化或作为业务 App 的基类。
template <typename First, typename... Others>
class System : public ManualSystem<First, Others...>
{
  using HostType = typename First::ParentType;
  using Order = system_detail::Order<First, Others...>;
  static constexpr bool distinct = system_detail::unique<First, Others...>;
  static_assert(distinct, "System 组件类型重复，请使用不同的派生类型");
  static_assert(Order::complete, "System 缺少 Depends 声明的组件");
  static_assert(Order::acyclic, "System 的 Depends 存在循环依赖");
  using Storage = std::conditional_t<distinct,
    decltype(system_detail::ordered_storage<First, Others...>(
      std::index_sequence_for<First, Others...>{})), system_detail::Storage<>>;
  Storage components_;

  template <typename T>
  static constexpr bool contains = system_detail::count<T, First, Others...> == 1;

  template <typename C>
  void bind_component()
  {
    if constexpr (requires { typename C::ComponentDependencies; }) {
      getComponent<C>().bind_dependencies(*this);
    }
  }

 public:
  template <typename... Config>
  explicit System(Config... config)
    : components_(static_cast<HostType &>(*this), config...)
  {
    static_assert((contains<typename Config::Target> && ...), "componentArgs 指向未声明的组件");
    static_assert(system_detail::unique<typename Config::Target...>, "同一组件只能配置一次");
    bind_component<First>();
    (bind_component<Others>(), ...);
  }

  template <typename T>
  T & getComponent()
  {
    if constexpr (contains<T>)
      return static_cast<system_detail::Slot<T> &>(components_).value;
    else
      static_assert(contains<T>, "getComponent<T> 请求的组件未在 System 中声明");
  }

  template <typename T>
  const T & getComponent() const
  {
    if constexpr (contains<T>)
      return static_cast<const system_detail::Slot<T> &>(components_).value;
    else
      static_assert(contains<T>, "getComponent<T> 请求的组件未在 System 中声明");
  }
};
}  // namespace tact

#endif
