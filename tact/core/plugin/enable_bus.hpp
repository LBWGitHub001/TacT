#ifndef TACT_CORE_PLUGIN_ENABLE_BUS_HPP
#define TACT_CORE_PLUGIN_ENABLE_BUS_HPP

#include <type_traits>
#include <utility>

#include "tact/core/memory/bus.hpp"
#include "tact/core/memory/local_bus.hpp"
#include "tact/core/memory/memory_bank.hpp"
#include "tact/core/plugin/iplugin.hpp"
#include "tact/core/plugin/scope.hpp"

namespace tact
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
  /// 沿 parent 追溯到宿主 GlobalMemoryBank（供 TransformBus 等自定义全局总线绑定）。
  GlobalMemoryBank & resolve_global_bank()
  {
    Derived & self = static_cast<Derived &>(*this);
    if constexpr (std::is_base_of_v<GlobalMemoryBank, Derived>) {
      return static_cast<GlobalMemoryBank &>(self);
    } else if constexpr (enable_bus_detail::HasParent<Derived>::value) {
      return self.parent().resolve_global_bank();
    } else {
      static_assert(
        enable_bus_detail::dependent_false_v<Derived>,
        "InitBus 需要能追溯到 enable_memory<Global>");
      return *static_cast<GlobalMemoryBank *>(nullptr);
    }
  }

  /// 沿 parent 取或创建槽，不把本节点记成 client。
  ///
  /// `CreateGlobalBus` 才登记诊断。子节点追溯时走本函数，避免父节点被误记。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 哪一份量
  /// @return 该 App 上唯一的 GlobalBus
  template <typename Type, typename Topic>
  GlobalBus<Type, Topic> & resolve_global()
  {
    Derived & self = static_cast<Derived &>(*this);
    if constexpr (enable_bus_detail::HasMemory<Derived, Type, Topic>::value) {
      return self.template memory<Type, Topic>();
    } else if constexpr (enable_bus_detail::HasParent<Derived>::value) {
      return self.parent().template resolve_global<Type, Topic>();
    } else {
      static_assert(
        enable_bus_detail::dependent_false_v<Derived>,
        "CreateGlobalBus 需要能追溯到 enable_memory<Global>");
      return *static_cast<GlobalBus<Type, Topic> *>(nullptr);
    }
  }

  /// 取或创建 Type+Topic 的 GlobalBus，并登记本节点使用了它。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 哪一份量
  /// @return 该 App 上唯一的 GlobalBus
  template <typename Type, typename Topic>
  GlobalBus<Type, Topic> & CreateGlobalBus()
  {
    static_assert(std::is_base_of_v<IPlugin, Derived>, "CreateGlobalBus 只属于组件");
    Derived & self = static_cast<Derived &>(*this);
    GlobalBus<Type, Topic> & bus = resolve_global<Type, Topic>();
    // init 期记账，给 struct_for_view。热路径 get/at 不走这里。
    plugin_detail::note_bus(
      self, plugin_detail::kBusGlobal, typeid(Type), typeid(Topic));
    return bus;
  }

  /// 按指针类型推导 Type+Topic，绑到 `CreateGlobalBus` 的槽。
  ///
  /// @param slot 组件上的 `GlobalBus<Type, Topic> *`
  template <typename Type, typename Topic>
  void bind(GlobalBus<Type, Topic> *& slot)
  {
    slot = &CreateGlobalBus<Type, Topic>();
    Derived & self = static_cast<Derived &>(*this);
    plugin_detail::note_bus(
      self, plugin_detail::kBusGlobal, typeid(Type), typeid(Topic), true, true);
  }

  /// 绑到只读/只写/读写句柄。Type+Topic 从句柄的 `payload_type` / `topic_type` 推导。
  ///
  /// @param slot `GlobalBus<Type, Topic>::ReadOnly` / `WriteOnly` / `ReadWrite`
  template <
    typename Handle,
    typename Type = typename Handle::payload_type,
    typename Topic = typename Handle::topic_type>
  void bind(Handle & slot)
  {
    slot = CreateGlobalBus<Type, Topic>();
    constexpr bool is_read =
      std::is_same_v<Handle, typename GlobalBus<Type, Topic>::ReadOnly> ||
      std::is_same_v<Handle, typename GlobalBus<Type, Topic>::ReadWrite>;
    constexpr bool is_write =
      std::is_same_v<Handle, typename GlobalBus<Type, Topic>::WriteOnly> ||
      std::is_same_v<Handle, typename GlobalBus<Type, Topic>::ReadWrite>;
    Derived & self = static_cast<Derived &>(*this);
    plugin_detail::note_bus(
      self, plugin_detail::kBusGlobal, typeid(Type), typeid(Topic), is_read, is_write);
  }
};

/// LocalBus 访问口。第一次申请时在 Module 的 enable_memory<Local> 里创建。
template <typename Derived>
class enable_bus<Derived, Local> : public bus_capability<Local>
{
 public:
  /// 沿 parent 取或创建槽，不把本节点记成 client。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 哪一份量
  /// @return 该 Module 上唯一的 LocalBus
  template <typename Type, typename Topic>
  LocalBus<Type, Topic> & resolve_local()
  {
    Derived & self = static_cast<Derived &>(*this);
    if constexpr (enable_bus_detail::HasLocal<Derived, Type, Topic>::value) {
      return self.template local<Type, Topic>();
    } else if constexpr (enable_bus_detail::HasParent<Derived>::value) {
      return self.parent().template resolve_local<Type, Topic>();
    } else {
      static_assert(
        enable_bus_detail::dependent_false_v<Derived>,
        "[TACT-E4002] 在没有局部存储宿主的层级使用 LocalBus");
      return *static_cast<LocalBus<Type, Topic> *>(nullptr);
    }
  }

  /// 取或创建 Type+Topic 的 LocalBus，并登记本节点使用了它。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 哪一份量
  /// @return 该 Module 上唯一的 LocalBus
  template <typename Type, typename Topic>
  LocalBus<Type, Topic> & CreateLocalBus()
  {
    static_assert(std::is_base_of_v<IPlugin, Derived>, "CreateLocalBus 只属于组件");
    Derived & self = static_cast<Derived &>(*this);
    LocalBus<Type, Topic> & bus = resolve_local<Type, Topic>();
    plugin_detail::note_bus(
      self, plugin_detail::kBusLocal, typeid(Type), typeid(Topic));
    return bus;
  }

  /// 按指针类型推导 Type+Topic，绑到 `CreateLocalBus` 的槽。
  ///
  /// @param slot 组件上的 `LocalBus<Type, Topic> *`
  template <typename Type, typename Topic>
  void bind(LocalBus<Type, Topic> *& slot)
  {
    slot = &CreateLocalBus<Type, Topic>();
  }

  /// 绑到只读句柄。Type+Topic 从句柄的 `payload_type` / `topic_type` 推导。
  ///
  /// @param slot `LocalBus<Type, Topic>::ReadOnly`
  template <
    typename Handle,
    typename Type = typename Handle::payload_type,
    typename Topic = typename Handle::topic_type>
  void bind(Handle & slot)
  {
    slot = CreateLocalBus<Type, Topic>();
  }
};

/// 按句柄作用域调用 Global/Local bind。混入 Module、Device、Process、Initial。
template <typename Derived>
class enable_bus_init
{
 public:
  template <typename Type, typename Topic>
  void InitBus(GlobalBus<Type, Topic> *& slot)
  {
    static_assert(
      std::is_base_of_v<bus_capability<Global>, Derived>,
      "InitBus 全局指针需要 GlobalBus 能力");
    // GCC 11 无法解析依赖对象上的 `对象.GlobalAccess::bind`。
    // 转换到 GlobalAccess 对应的基类引用后调用同一个 bind，绑定目标和重载选择保持不变。
    static_cast<typename Derived::GlobalAccess &>(
      static_cast<Derived &>(*this)).bind(slot);
  }

  template <typename Type, typename Topic>
  void InitBus(LocalBus<Type, Topic> *& slot)
  {
    static_assert(
      std::is_base_of_v<bus_capability<Local>, Derived>,
      "[TACT-E4002] 在没有局部存储宿主的层级使用 LocalBus");
    // 与全局绑定相同，经 LocalAccess 基类引用调用原来的 bind。
    static_cast<typename Derived::LocalAccess &>(
      static_cast<Derived &>(*this)).bind(slot);
  }

  /// 绑定一个总线句柄。按 `scope_type` 选择全局、局部或 TransformBus 槽。
  template <typename Handle>
  void InitBus(Handle & slot)
  {
    Derived & self = static_cast<Derived &>(*this);
    if constexpr (requires(Handle & h, GlobalMemoryBank & b, IPlugin & c) { h.bind_from(b, c); }) {
      static_assert(
        std::is_base_of_v<bus_capability<Global>, Derived>,
        "InitBus TransformBus 句柄需要 GlobalBus 能力");
      slot.bind_from(
        static_cast<typename Derived::GlobalAccess &>(self).resolve_global_bank(),
        static_cast<IPlugin &>(self));
    } else if constexpr (requires(Handle & h, GlobalMemoryBank & b) { h.bind_from(b); }) {
      static_assert(
        std::is_base_of_v<bus_capability<Global>, Derived>,
        "InitBus TransformBus 句柄需要 GlobalBus 能力");
      slot.bind_from(
        static_cast<typename Derived::GlobalAccess &>(self).resolve_global_bank());
    } else if constexpr (std::is_same_v<typename Handle::scope_type, Global>) {
      static_assert(
        std::is_base_of_v<bus_capability<Global>, Derived>,
        "InitBus 全局句柄需要 GlobalBus 能力");
      static_cast<typename Derived::GlobalAccess &>(self).bind(slot);
    } else if constexpr (std::is_same_v<typename Handle::scope_type, Local>) {
      static_assert(
        std::is_base_of_v<bus_capability<Local>, Derived>,
        "[TACT-E4002] 在没有局部存储宿主的层级使用 LocalBus");
      static_cast<typename Derived::LocalAccess &>(self).bind(slot);
    } else {
      static_assert(
        enable_bus_detail::dependent_false_v<Handle>,
        "InitBus 需要 GlobalRead/Write/RW 或 LocalRead/Write/RW");
    }
  }

  /// 混合绑定多个全局或局部句柄。
  template <typename First, typename Second, typename... Rest>
  void InitBus(First & first, Second & second, Rest &... rest)
  {
    InitBus(first);
    InitBus(second, rest...);
  }

  /// 绑定 TransformBus 句柄或 TfView，并自动向 StructView 登记读写权限。
  template <typename TfHandle>
  void initTransform(TfHandle & slot)
  {
    static_assert(
      std::is_base_of_v<bus_capability<Global>, Derived>,
      "initTransform 需要 GlobalBus 能力");
    Derived & self = static_cast<Derived &>(*this);
    GlobalMemoryBank & bank =
      static_cast<typename Derived::GlobalAccess &>(self).resolve_global_bank();
    if constexpr (requires(TfHandle & h, GlobalMemoryBank & b, IPlugin & c) { h.bind_from(b, c); }) {
      slot.bind_from(bank, static_cast<IPlugin &>(self));
    } else {
      slot.bind_from(bank);
    }
  }

  /// 混合绑定多个 TransformBus 句柄或 TfView。
  template <typename First, typename Second, typename... Rest>
  void initTransform(First & first, Second & second, Rest &... rest)
  {
    initTransform(first);
    initTransform(second, rest...);
  }

  /// 把参数读取器绑到当前应用的 ParamTable。
  /// @param reader `ParamReader`，须已包含 YAML 参数头
  template <typename Reader>
  void initParam(Reader & reader)
  {
    InitBus(reader.table);
  }
};

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_ENABLE_BUS_HPP
