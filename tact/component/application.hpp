#ifndef TACT_COMPONENT_APPLICATION_HPP
#define TACT_COMPONENT_APPLICATION_HPP

#include <array>
#include <tuple>
#include <type_traits>
#include <utility>

#include "tact/core/check/check_application.hpp"
#include "tact/core/plugin/dependencies.hpp"
#include "tact/core/plugin/plugin.hpp"
#include "tact/port/enable_wire.hpp"
#if defined(TACT_RUNTIME) || defined(__unix__) || defined(__APPLE__)
#include "tact/component/exiter.hpp"
#endif

namespace tact
{

/// 预设 App 层组件：全局 Memory + GlobalBus + 本实例上的 Port 接线表。
///
/// 自身作为 enable_bus 的 CRTP Derived。`enable_wire` 把 PortBank 挂在本对象上，
/// 两个 Application 实例互不抢 Topic。
///
/// @tparam Extra 额外 mixin。首项为组件时使用下方的自动装配特化。
template <typename... Extra>
class Application : public Plugin<
                      Highest,
                      layer::Application,
                      enable_memory<Global>,
                      enable_bus<Application<Extra...>, Global>,
                      enable_wire,
                      Extra...>
{
 public:
  Application() = default;

  Application(const Application &) = delete;
  Application & operator=(const Application &) = delete;

  /// 只执行装配校验、接线检查与 `bind_topology()`，不触发硬件 `init()`。
  /// 供构建期 StructView 导出在无硬件环境下运行。
  void init_topology()
  {
    validate_assembly();
    this->validate_wires(this->diagnostics);
    this->bind_topology_tree();
  }

  /// 串行初始化整棵组件树。必须在 `run` / `spin` / `spin_once` 之前调用。
  ///
  /// 覆盖 `IPlugin::init`：本函数走 `init_tree()`，链顶不再虚调自己。
  /// 各子节点的虚 `init()` 才是用户一次性准备。Initial / Process / Device 都会被走到。
  /// @throws std::logic_error 已注册的 Topic 缺少对端
  void init() override
  {
    validate_assembly();
    this->validate_wires(this->diagnostics);
    this->init_tree();
  }

  /// 给混了 `enable_thread` 的直接子组件各开一条线程跑 `spin()`，阻塞到
  /// `request_stop` 再 join。Initial、Router、Device、Process 不开框架线程。
  ///
  /// 定义 `TACT_RUNTIME` 时先挂 SIGINT / SIGTERM，离开 `spin` 再回收监听线程。
  /// 结构图导出不要定义该宏，以免改进程信号掩码。
  void spin() override
  {
    validate_assembly();
#ifdef TACT_RUNTIME
    exiter_.listen(*this);
    try {
      this->spin_threaded_children();
    } catch (...) {
      exiter_.join();
      throw;
    }
    exiter_.join();
#else
    this->spin_threaded_children();
#endif
  }

#if defined(__unix__) || defined(__APPLE__)
  /// 在本调用期间临时启用 SIGINT / SIGTERM 优雅停机（无需 `-DTACT_RUNTIME=1`）。
  /// 不会修改 Application 构造时的进程信号掩码，不影响结构图导出与普通单元测试。
  void spin_with_signals()
  {
    validate_assembly();
    Exiter local_exiter;
    local_exiter.listen(*this);
    try {
      this->spin_threaded_children();
    } catch (...) {
      local_exiter.join();
      throw;
    }
    local_exiter.join();
  }
#endif

 private:
  virtual void validate_assembly() const {}

#ifdef TACT_RUNTIME
  Exiter exiter_;
#endif
};

namespace check_detail
{
// Initial and other portless plugins still participate in the instance check.
template <typename T>
using wiring_entry = std::conditional_t<has_ports_tuple<T>::value,
                                        std::tuple<T>, std::tuple<>>;

template <typename... Wired>
consteval bool check_assembly_wires(std::tuple<Wired...> *)
{
  return check_application<Wired...>();
}

template <typename Host, typename... Components>
consteval bool check_assembly()
{
  static_assert(std::is_same_v<typename Host::LayerType, layer::Application>,
                "Application 的直接组件必须挂在 Application 上，Process 应由 Module 持有");
  static_assert((std::is_same_v<Host, typename Components::ParentType> && ...),
                "Application 的直接组件必须使用相同的 Host");
  static_assert((std::is_base_of_v<IPlugin, Components> && ...),
                "Application 只能声明 TacT 组件");
  using Wired = decltype(std::tuple_cat(std::declval<wiring_entry<Components>>()...));
  return check_assembly_wires(static_cast<Wired *>(nullptr));
}
}  // namespace check_detail

/// 从首个组件推导共同的 Application 宿主。每个直接子实例声明一次。
/// 组件由业务类按依赖顺序构造，声明顺序不影响初始化顺序。
template <typename First, typename... Others>
class ManualApplication : public First::ParentType
{
  using AssemblyHost = typename First::ParentType;
  static_assert(check_detail::check_assembly<AssemblyHost, First, Others...>());

 public:
  using AssemblyHost::AssemblyHost;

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

namespace assembly_detail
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

  // Dataflow is a preference, not a lifetime constraint. Feedback may be legal.
  template <typename Producer, typename... P>
  static consteval bool reads_from(std::tuple<P...> *)
  {
    if constexpr (check_detail::has_ports_tuple<Producer>::value) {
      using Outputs = typename Producer::PortsTuple;
      return ((check_detail::is_in_port_v<P> &&
               check_detail::tuple_has_out<typename check_detail::PortTopic<P>::type>(
                 static_cast<Outputs *>(nullptr))) || ...);
    }
    return false;
  }

  template <typename Consumer>
  static consteval auto upstream()
  {
    if constexpr (check_detail::has_ports_tuple<Consumer>::value) {
      using Inputs = typename Consumer::PortsTuple;
      return std::array<bool, n>{reads_from<Components>(static_cast<Inputs *>(nullptr))...};
    } else {
      return std::array<bool, n>{};
    }
  }

  static consteval auto sort()
  {
    std::array<std::array<bool, n>, n> graph{
      edges(static_cast<typename Dependencies<Components>::type *>(nullptr))...};
    const std::array<std::array<bool, n>, n> inputs{upstream<Components>()...};
    std::array<std::size_t, n> required{}, pending{}, order{};
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        required[i] += graph[i][j];
        pending[i] += inputs[i][j];
      }
    }
    std::array<bool, n> used{};
    for (std::size_t i = 0; i < n; ++i) {
      std::size_t next = n;
      for (std::size_t j = 0; j < n; ++j) {
        if (used[j] || required[j] != 0) continue;
        if (next == n) next = j;
        if (pending[j] == 0) {
          next = j;
          break;
        }
      }
      if (next == n) {
        order[0] = n;
        break;
      }
      used[next] = true;
      order[i] = next;
      for (std::size_t j = 0; j < n; ++j) {
        required[j] -= graph[j][next];
        pending[j] -= inputs[j][next];
      }
    }
    return order;
  }

  static constexpr auto indices = sort();
  static constexpr bool acyclic = indices[0] != n;

  template <std::size_t I>
  using At = std::tuple_element_t<indices[0] == n ? I : indices[I], std::tuple<Components...>>;
};

/// 保存传给组件构造函数的 `componentArgs` 左值引用。
///
/// GCC 11 拒绝在基类初始化列表中同时展开组件包和参数包。把参数包先收进这个对象，
/// 每个 Slot 只展开一次组件包，再按原顺序取出这些引用交给 `construct`。
/// 引用不复制参数，组件仍直接构造在最终存储位置。
///
/// @tparam Config `componentArgs` 的类型
template <typename... Config>
struct ConfigRefs
{
  std::tuple<Config &...> values;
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

  /// 用保存的构造参数引用直接初始化组件。
  ///
  /// @param host 组件的宿主
  /// @param config 与原构造参数一一对应的左值引用
  template <typename Host, typename... Config>
  explicit Slot(Host & host, ConfigRefs<Config...> config)
    : value(std::apply(
        [&host](Config &... args) -> C { return construct(host, args...); },
        config.values))
  {}
};

template <typename... C>
struct Storage : Slot<C>...
{
  /// 按基类声明顺序构造全部组件，并把同一组构造参数传给每个 Slot。
  ///
  /// @param host 组件的宿主
  /// @param config 用户传入的 `componentArgs`
  template <typename Host, typename... Config>
  explicit Storage(Host & host, Config &... config)
    : Slot<C>(
        host,
        ConfigRefs<Config...>{std::forward_as_tuple(config...)})...
  {}
};

template <typename... C, std::size_t... I>
auto ordered_storage(std::index_sequence<I...>)
  -> Storage<typename Order<C...>::template At<I>...>;
}  // namespace assembly_detail

/// 自动持有直接组件。可直接实例化或作为业务 App 的基类。
template <typename First, typename... Others>
  requires std::is_base_of_v<IPlugin, First>
class Application<First, Others...> : public ManualApplication<First, Others...>
{
  using HostType = typename First::ParentType;
  using Order = assembly_detail::Order<First, Others...>;
  static constexpr bool distinct = assembly_detail::unique<First, Others...>;
  static_assert(distinct, "Application 组件类型重复，请使用不同的派生类型");
  static_assert(Order::complete, "Application 缺少 Depends 声明的组件");
  static_assert(Order::acyclic, "Application 的 Depends 存在循环依赖");
  using Storage = std::conditional_t<distinct,
    decltype(assembly_detail::ordered_storage<First, Others...>(
      std::index_sequence_for<First, Others...>{})), assembly_detail::Storage<>>;
  Storage components_;

  template <typename T>
  static constexpr bool contains = assembly_detail::count<T, First, Others...> == 1;

  template <typename C>
  void bind_component()
  {
    if constexpr (requires { typename C::ComponentDependencies; }) {
      getComponent<C>().bind_dependencies(*this);
    }
  }

 public:
  template <typename... Config>
  explicit Application(Config... config)
    : components_(static_cast<HostType &>(*this), config...)
  {
    static_assert((contains<typename Config::Target> && ...), "componentArgs 指向未声明的组件");
    static_assert(assembly_detail::unique<typename Config::Target...>, "同一组件只能配置一次");
    bind_component<First>();
    (bind_component<Others>(), ...);
  }

  template <typename T>
  T & getComponent()
  {
    if constexpr (contains<T>)
      return static_cast<assembly_detail::Slot<T> &>(components_).value;
    else
      static_assert(contains<T>, "getComponent<T> 请求的组件未在 Application 中声明");
  }

  template <typename T>
  const T & getComponent() const
  {
    if constexpr (contains<T>)
      return static_cast<const assembly_detail::Slot<T> &>(components_).value;
    else
      static_assert(contains<T>, "getComponent<T> 请求的组件未在 Application 中声明");
  }
};
}  // namespace tact

#endif
