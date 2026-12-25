#ifndef TACT_CORE_PLUGIN_ENABLE_PORT_HPP
#define TACT_CORE_PLUGIN_ENABLE_PORT_HPP

#include <cstdint>
#include <tuple>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <vector>

#include "tact/core/check/port_traits.hpp"
#include "tact/core/data/data_handle.hpp"
#include "tact/core/data/topic.hpp"
#include "tact/core/plugin/iplugin.hpp"
#include "tact/core/port/doorbell.hpp"

namespace tact
{

template <typename Derived, typename Trig, typename Enable>
class enable_trigger;

namespace enable_port_detail
{

enum class FindKind
{
  StreamOut,
  StreamIn,
  ReliableOut,
  ReliableIn,
  AnyIn
};

template <typename P, FindKind Kind>
constexpr bool match_kind()
{
  using check_detail::is_in_port_v;
  using check_detail::is_out_port_v;
  using check_detail::is_reliable_port_v;
  using check_detail::is_stream_port_v;
  if constexpr (Kind == FindKind::StreamOut) {
    return is_out_port_v<P> && is_stream_port_v<P>;
  } else if constexpr (Kind == FindKind::StreamIn) {
    return is_in_port_v<P> && is_stream_port_v<P>;
  } else if constexpr (Kind == FindKind::ReliableOut) {
    return is_out_port_v<P> && is_reliable_port_v<P>;
  } else if constexpr (Kind == FindKind::ReliableIn) {
    return is_in_port_v<P> && is_reliable_port_v<P>;
  } else {
    return is_in_port_v<P>;
  }
}

template <typename Wanted, FindKind Kind, typename... Ports>
struct FindPort
{
  using type = void;
};

template <typename Wanted, FindKind Kind, typename First, typename... Rest>
struct FindPort<Wanted, Kind, First, Rest...>
{
  using type = std::conditional_t<
    match_kind<First, Kind>() && std::is_same_v<Wanted, typename First::TopicTag>,
    First,
    typename FindPort<Wanted, Kind, Rest...>::type>;
};

}  // namespace enable_port_detail

/// 本组件的开放接口。公开继承端口类型，热路径无虚函数。
///
/// 流水线用 `send` / `get`；可靠交付用 `deliver` / `take`。
///
/// @tparam Ports InPort / OutPort / RequestPort / ResponsePort 列表
template <typename... Ports>
class enable_port : public port_capability, public Ports...
{
  template <typename Derived, typename Trig, typename Enable>
  friend class enable_trigger;

 public:
  using PortsTuple = std::tuple<Ports...>;

  /// 按 Topic 类型判断对应输出端是否已连接订阅者。
  template <typename Topic>
  bool has_subscriber() const noexcept
  {
    using StreamPort = typename enable_port_detail::FindPort<
      Topic, enable_port_detail::FindKind::StreamOut, Ports...>::type;
    if constexpr (!std::is_void_v<StreamPort>) {
      return static_cast<const StreamPort &>(*this).has_subscriber();
    } else {
      using ReliablePort = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::ReliableOut, Ports...>::type;
      if constexpr (!std::is_void_v<ReliablePort>) {
        return static_cast<const ReliablePort &>(*this).has_subscriber();
      } else {
        static_assert(!std::is_void_v<ReliablePort>, "[TACT-E1009] 写入未声明的输出");
        return false;
      }
    }
  }

  /// 按编译期名字判断对应输出端是否已连接订阅者。
  template <FixedString Name>
  bool has_subscriber() const noexcept
  {
    return has_subscriber<Topic<Name>>();
  }

  /// 按 Topic 类型写入对应 OutPort（覆盖）。内部与泛型组件使用。
  template <typename Topic, typename Value>
  void send(Value && value)
  {
    using Port = typename enable_port_detail::FindPort<
      Topic, enable_port_detail::FindKind::StreamOut, Ports...>::type;
    if constexpr (std::is_void_v<Port>) {
      using Other = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::ReliableOut, Ports...>::type;
      if constexpr (!std::is_void_v<Other>) {
        static_assert(std::is_void_v<Other>, "[TACT-E1011] 收发函数与端口类别不符");
      } else {
        static_assert(!std::is_void_v<Port>, "[TACT-E1009] 写入未声明的输出");
      }
    } else {
      using Payload = typename check_detail::PortPayload<Port>::type;
      if constexpr (
        !std::is_constructible_v<Payload, Value> &&
        !std::is_constructible_v<DataHandle<Payload>, Value>) {
        static_assert(
          std::is_constructible_v<Payload, Value>,
          "[TACT-E1010] 发送值不能按端口契约构造载荷");
      } else {
        static_cast<Port &>(*this).send(std::forward<Value>(value));
      }
    }
  }

  /// 按编译期名字写入对应 OutPort（覆盖）。
  template <FixedString Name, typename Value>
  void send(Value && value)
  {
    send<Topic<Name>>(std::forward<Value>(value));
  }

  /// 按 Topic 类型读对应 InPort（不 ack）。
  template <typename Topic>
  const auto * get() const
  {
    using Port = typename enable_port_detail::FindPort<
      Topic, enable_port_detail::FindKind::StreamIn, Ports...>::type;
    if constexpr (std::is_void_v<Port>) {
      using Other = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::ReliableIn, Ports...>::type;
      if constexpr (!std::is_void_v<Other>) {
        static_assert(std::is_void_v<Other>, "[TACT-E1011] 收发函数与端口类别不符");
      } else {
        static_assert(!std::is_void_v<Port>, "[TACT-E1008] 读取未声明的输入");
      }
    } else {
      return static_cast<const Port &>(*this).get();
    }
  }

  /// 按编译期名字读对应 InPort（不 ack）。
  template <FixedString Name>
  const auto * get() const
  {
    return get<Topic<Name>>();
  }

  /// 按 Topic 类型取 InPort 句柄，供零拷贝转发。
  template <typename Topic>
  auto handle() const
  {
    using Port = typename enable_port_detail::FindPort<
      Topic, enable_port_detail::FindKind::StreamIn, Ports...>::type;
    if constexpr (std::is_void_v<Port>) {
      using Other = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::ReliableIn, Ports...>::type;
      if constexpr (!std::is_void_v<Other>) {
        static_assert(std::is_void_v<Other>, "[TACT-E1011] 收发函数与端口类别不符");
      } else {
        static_assert(!std::is_void_v<Port>, "[TACT-E1008] 读取未声明的输入");
      }
    } else {
      return static_cast<const Port &>(*this).handle();
    }
  }

  /// 按编译期名字取 InPort 句柄。
  template <FixedString Name>
  auto handle() const
  {
    return handle<Topic<Name>>();
  }

  /// 按 Topic 类型粘性读取对应 InPort（保持最新值，不推进 consume 游标）。
  template <typename Topic>
  const auto * peek() const
  {
    return get<Topic>();
  }

  /// 按编译期名字粘性读取对应 InPort。
  template <FixedString Name>
  const auto * peek() const
  {
    return peek<Topic<Name>>();
  }

  /// 按 Topic 类型粘性读取对应 InPort 句柄。
  template <typename Topic>
  auto peek_handle() const
  {
    return handle<Topic>();
  }

  /// 按编译期名字粘性读取对应 InPort 句柄。
  template <FixedString Name>
  auto peek_handle() const
  {
    return peek_handle<Topic<Name>>();
  }

  /// 按 Topic 类型消费一次对应 InPort（同一 generation 仅消费一次）。
  template <typename Topic>
  const auto * consume()
  {
    using Port = typename enable_port_detail::FindPort<
      Topic, enable_port_detail::FindKind::StreamIn, Ports...>::type;
    if constexpr (std::is_void_v<Port>) {
      using Other = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::ReliableIn, Ports...>::type;
      if constexpr (!std::is_void_v<Other>) {
        static_assert(std::is_void_v<Other>, "[TACT-E1011] 收发函数与端口类别不符");
      } else {
        static_assert(!std::is_void_v<Port>, "[TACT-E1008] 读取未声明的输入");
      }
    } else {
      return static_cast<Port &>(*this).consume();
    }
  }

  /// 按编译期名字消费一次对应 InPort。
  template <FixedString Name>
  const auto * consume()
  {
    return consume<Topic<Name>>();
  }

  /// 按 Topic 类型消费一次对应 InPort 句柄。
  template <typename Topic>
  auto consume_handle()
  {
    using Port = typename enable_port_detail::FindPort<
      Topic, enable_port_detail::FindKind::StreamIn, Ports...>::type;
    if constexpr (std::is_void_v<Port>) {
      using Other = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::ReliableIn, Ports...>::type;
      if constexpr (!std::is_void_v<Other>) {
        static_assert(std::is_void_v<Other>, "[TACT-E1011] 收发函数与端口类别不符");
      } else {
        static_assert(!std::is_void_v<Port>, "[TACT-E1008] 读取未声明的输入");
      }
    } else {
      return static_cast<Port &>(*this).consume_handle();
    }
  }

  /// 按编译期名字消费一次对应 InPort 句柄。
  template <FixedString Name>
  auto consume_handle()
  {
    return consume_handle<Topic<Name>>();
  }

  /// 按 Topic 类型可靠写入对应 ResponsePort。
  template <typename Topic, typename Value>
  void deliver(Value && value)
  {
    using Port = typename enable_port_detail::FindPort<
      Topic, enable_port_detail::FindKind::ReliableOut, Ports...>::type;
    if constexpr (std::is_void_v<Port>) {
      using Other = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::StreamOut, Ports...>::type;
      if constexpr (!std::is_void_v<Other>) {
        static_assert(std::is_void_v<Other>, "[TACT-E1011] 收发函数与端口类别不符");
      } else {
        static_assert(!std::is_void_v<Port>, "[TACT-E1009] 写入未声明的输出");
      }
    } else {
      using Payload = typename check_detail::PortPayload<Port>::type;
      if constexpr (
        !std::is_constructible_v<Payload, Value> &&
        !std::is_constructible_v<DataHandle<Payload>, Value>) {
        static_assert(
          std::is_constructible_v<Payload, Value>,
          "[TACT-E1010] 发送值不能按端口契约构造载荷");
      } else {
        static_cast<Port &>(*this).deliver(std::forward<Value>(value));
      }
    }
  }

  /// 按编译期名字可靠写入对应 ResponsePort。
  template <FixedString Name, typename Value>
  void deliver(Value && value)
  {
    deliver<Topic<Name>>(std::forward<Value>(value));
  }

  /// 按 Topic 类型可靠读取对应 RequestPort，并确认交付。
  template <typename Topic>
  const auto * take()
  {
    using Port = typename enable_port_detail::FindPort<
      Topic, enable_port_detail::FindKind::ReliableIn, Ports...>::type;
    if constexpr (std::is_void_v<Port>) {
      using Other = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::StreamIn, Ports...>::type;
      if constexpr (!std::is_void_v<Other>) {
        static_assert(std::is_void_v<Other>, "[TACT-E1011] 收发函数与端口类别不符");
      } else {
        static_assert(!std::is_void_v<Port>, "[TACT-E1008] 读取未声明的输入");
      }
    } else {
      return static_cast<Port &>(*this).take();
    }
  }

  /// 按编译期名字可靠读取对应 RequestPort。
  template <FixedString Name>
  const auto * take()
  {
    return take<Topic<Name>>();
  }

 protected:
  /// @tparam Topic 要读 generation 的入端
  /// @return 该入端的 generation；未声明则编译失败
  template <typename Topic>
  std::uint64_t port_generation() const
  {
    using Port = typename enable_port_detail::FindPort<
      Topic, enable_port_detail::FindKind::AnyIn, Ports...>::type;
    if constexpr (std::is_void_v<Port>) {
      using OutS = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::StreamOut, Ports...>::type;
      using OutR = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::ReliableOut, Ports...>::type;
      if constexpr (!std::is_void_v<OutS> || !std::is_void_v<OutR>) {
        static_assert(
          std::is_void_v<OutS> && std::is_void_v<OutR>, "[TACT-E2003] Listen 指向输出端");
      } else {
        static_assert(!std::is_void_v<Port>, "[TACT-E2002] Listen 指定的名字在本组件不存在");
      }
      return 0;
    } else {
      return static_cast<const Port &>(*this).generation();
    }
  }

  template <FixedString Name>
  std::uint64_t port_generation() const
  {
    return port_generation<Topic<Name>>();
  }

  /// 把本组件的端口登记到 Application 的 PortBank。
  ///
  /// 必须在 Plugin 记下 `parent_` 之后调用。`Module` 构造函数会调。
  ///
  /// @tparam Host 链顶 Application（须能转到 PortBank）
  /// @param host `highest()` 返回的 Application
  /// @throws std::logic_error 该 App 上 Topic 重复、种类混用或 Type 不一致
  template <typename Host>
  void install_ports(Host & host)
  {
    if constexpr (sizeof...(Ports) > 0) {
      (static_cast<Ports &>(*this).bind(host), ...);
    }
  }

  /// 等到 Topic 对应入端的 generation 比上次 wait 时更新。
  /// @tparam Topic DriveTopic
  template <typename Topic>
  void wait_for_input()
  {
    using Port = typename enable_port_detail::FindPort<
      Topic, enable_port_detail::FindKind::AnyIn, Ports...>::type;
    if constexpr (std::is_void_v<Port>) {
      using OutS = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::StreamOut, Ports...>::type;
      using OutR = typename enable_port_detail::FindPort<
        Topic, enable_port_detail::FindKind::ReliableOut, Ports...>::type;
      if constexpr (!std::is_void_v<OutS> || !std::is_void_v<OutR>) {
        static_assert(
          std::is_void_v<OutS> && std::is_void_v<OutR>, "[TACT-E2003] Listen 指向输出端");
      } else {
        static_assert(!std::is_void_v<Port>, "[TACT-E2002] Listen 指定的名字在本组件不存在");
      }
    } else {
      auto & in = static_cast<Port &>(*this);
      in.wait_until(last_input_generation_);
      last_input_generation_ = in.generation();
    }
  }

  template <FixedString Name>
  void wait_for_input()
  {
    wait_for_input<Topic<Name>>();
  }

  /// 把多输入触发器共享门铃挂接到指定入端。
  template <typename Topic>
  void attach_port_doorbell(Doorbell * db)
  {
    using Port = typename enable_port_detail::FindPort<
      Topic, enable_port_detail::FindKind::AnyIn, Ports...>::type;
    if constexpr (!std::is_void_v<Port>) {
      static_cast<Port &>(*this).set_doorbell(db);
    }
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
  template <typename Port>
  static void emit_port(std::vector<plugin_detail::PortInfo> & out)
  {
    out.push_back(plugin_detail::PortInfo{
      check_detail::is_out_port_v<Port>,
      &typeid(typename Port::TopicTag),
      nullptr,
      nullptr,
      check_detail::is_strict_out_port_v<Port>});
  }

  std::uint64_t last_input_generation_ = 0;
};

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_ENABLE_PORT_HPP
