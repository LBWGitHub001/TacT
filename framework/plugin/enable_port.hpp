#ifndef REFACTOR_FRAMEWORK_PLUGIN_ENABLE_PORT_HPP
#define REFACTOR_FRAMEWORK_PLUGIN_ENABLE_PORT_HPP

#include <cstdint>
#include <tuple>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <vector>

#include "framework/plugin/enable_wire.hpp"
#include "framework/plugin/iplugin.hpp"
#include "framework/port/ports.hpp"

namespace ckyf
{

template <typename Derived, typename Trig>
class enable_trigger;

namespace enable_port_detail
{

template <typename Wanted, typename... Ports>
struct FindOut
{
  using type = void;
};

template <typename Wanted, typename Type, typename Topic, typename... Rest>
struct FindOut<Wanted, OutPort<Type, Topic>, Rest...>
{
  using type = std::conditional_t<
    std::is_same_v<Wanted, Topic>,
    OutPort<Type, Topic>,
    typename FindOut<Wanted, Rest...>::type>;
};

template <typename Wanted, typename First, typename... Rest>
struct FindOut<Wanted, First, Rest...>
{
  using type = typename FindOut<Wanted, Rest...>::type;
};

template <typename Wanted, typename... Ports>
struct FindIn
{
  using type = void;
};

template <typename Wanted, typename Type, typename Topic, typename... Rest>
struct FindIn<Wanted, InPort<Type, Topic>, Rest...>
{
  using type = std::conditional_t<
    std::is_same_v<Wanted, Topic>,
    InPort<Type, Topic>,
    typename FindIn<Wanted, Rest...>::type>;
};

template <typename Wanted, typename First, typename... Rest>
struct FindIn<Wanted, First, Rest...>
{
  using type = typename FindIn<Wanted, Rest...>::type;
};

template <typename P>
constexpr bool pack_is_in_v = false;

template <typename Type, typename Topic>
constexpr bool pack_is_in_v<InPort<Type, Topic>> = true;

template <typename... Ports>
struct FirstIn
{
  using type = void;
};

template <typename Type, typename Topic, typename... Rest>
struct FirstIn<InPort<Type, Topic>, Rest...>
{
  using type = InPort<Type, Topic>;
};

template <typename First, typename... Rest>
struct FirstIn<First, Rest...> : FirstIn<Rest...>
{};

}  // namespace enable_port_detail

/// 本组件的开放接口。公开继承 InPort / OutPort，热路径无虚函数。
///
/// 继承 `port_capability` 供 `struct_for_view` 探测是否打开了 Port。
///
/// @tparam Ports InPort / OutPort 列表
template <typename... Ports>
class enable_port : public port_capability, public Ports...
{
  template <typename Derived, typename Trig>
  friend class enable_trigger;

 public:
  using PortsTuple = std::tuple<Ports...>;

  /// 按 Topic 写入对应 OutPort。
  /// @tparam Topic 输出标签
  /// @param value 载荷
  template <typename Topic, typename Value>
  void send(Value && value)
  {
    using Port = typename enable_port_detail::FindOut<Topic, Ports...>::type;
    static_assert(!std::is_void_v<Port>, "send 未声明的 Topic");
    static_cast<Port &>(*this).send(std::forward<Value>(value));
  }

  /// 按 Topic 读对应 InPort。
  /// @tparam Topic 输入标签
  /// @return 当前载荷；未到达为空
  template <typename Topic>
  const auto * get() const
  {
    using Port = typename enable_port_detail::FindIn<Topic, Ports...>::type;
    static_assert(!std::is_void_v<Port>, "get 未声明的 Topic");
    return static_cast<const Port &>(*this).get();
  }

  /// @return 唯一 InPort 的 generation；无 In 则编译失败
  std::uint64_t input_generation() const
  {
    constexpr int n_in = ((enable_port_detail::pack_is_in_v<Ports> ? 1 : 0) + ... + 0);
    static_assert(n_in == 1, "input_generation 恰好一个 InPort");
    using In = typename enable_port_detail::FirstIn<Ports...>::type;
    return static_cast<const In &>(*this).generation();
  }

 protected:
  /// 把本组件的端口登记到 Application 的 PortBank。
  ///
  /// 必须在 Plugin 记下 `parent_` 之后调用：端口是 mixin 基类，构造时还走不到
  /// `highest()`。`Module` 构造函数会调。
  ///
  /// @tparam Host 链顶 Application（须带 `enable_wire`）
  /// @param host `highest()` 返回的 Application
  /// @throws std::logic_error 该 App 上 Topic 重复或 Type 不一致
  template <typename Host>
  void install_ports(Host & host)
  {
    static_assert(
      std::is_base_of_v<enable_wire, std::remove_reference_t<Host>>,
      "Port 必须接到带 enable_wire 的 Application");
    auto & bank = static_cast<enable_wire &>(host);
    (static_cast<Ports &>(*this).bind(bank), ...);
  }

  /// 等到唯一 InPort 的 generation 比上次 wait 时更新。InputTrigger 用。
  void wait_for_input()
  {
    constexpr int n_in = ((enable_port_detail::pack_is_in_v<Ports> ? 1 : 0) + ... + 0);
    static_assert(n_in == 1, "wait_for_input 恰好一个 InPort");
    using In = typename enable_port_detail::FirstIn<Ports...>::type;
    auto & in = static_cast<In &>(*this);
    in.wait_until(last_input_generation_);
    last_input_generation_ = in.generation();
  }

  /// 叫醒各端口上正在 wait_until 的线程。
  void request_port_stop()
  {
    if constexpr (sizeof...(Ports) > 0) {
      (static_cast<Ports &>(*this).stop_wait(), ...);
    }
  }

  /// 把各端口的方向和 Topic 的 `type_info` 写入 `out`，供 `struct_info` 用。
  /// @param out 追加目标
  void collect_ports(std::vector<plugin_detail::PortInfo> & out) const
  {
    (emit_port<Ports>(out), ...);
  }

 private:
  template <typename Type, typename Topic>
  static void emit_port_impl(
    std::vector<plugin_detail::PortInfo> & out, const OutPort<Type, Topic> *)
  {
    out.push_back(plugin_detail::PortInfo{true, &typeid(Topic), nullptr});
  }

  template <typename Type, typename Topic>
  static void emit_port_impl(
    std::vector<plugin_detail::PortInfo> & out, const InPort<Type, Topic> *)
  {
    out.push_back(plugin_detail::PortInfo{false, &typeid(Topic), nullptr});
  }

  template <typename Port>
  static void emit_port(std::vector<plugin_detail::PortInfo> & out)
  {
    emit_port_impl(out, static_cast<const Port *>(nullptr));
  }

  std::uint64_t last_input_generation_ = 0;
};

}  // namespace ckyf

#endif  // REFACTOR_FRAMEWORK_PLUGIN_ENABLE_PORT_HPP
