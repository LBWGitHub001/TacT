#ifndef TACT_CORE_CHECK_CHECK_APPLICATION_HPP
#define TACT_CORE_CHECK_CHECK_APPLICATION_HPP

#include <cstddef>
#include <tuple>
#include <type_traits>

#include "tact/core/check/check_module.hpp"
#include "tact/core/check/port_traits.hpp"

namespace tact
{
namespace check_detail
{

template <typename Topic, typename... Ports>
constexpr std::size_t count_in_topic()
{
  return (
    (is_in_port_v<Ports> && std::is_same_v<typename PortTopic<Ports>::type, Topic> ? 1 : 0) + ... +
    0);
}

template <typename Topic, typename... Ports>
constexpr std::size_t count_out_topic()
{
  return (
    (is_out_port_v<Ports> && std::is_same_v<typename PortTopic<Ports>::type, Topic> ? 1 : 0) + ... +
    0);
}

template <typename Topic, typename Port, typename... Ports>
constexpr auto payload_if_topic()
{
  if constexpr (std::is_same_v<typename PortTopic<Port>::type, Topic>) {
    return typename PortPayload<Port>::type{};
  } else {
    return payload_if_topic<Topic, Ports...>();
  }
}

template <typename Topic, typename... Ports>
constexpr bool topic_in_is_stream()
{
  return (
    (is_in_port_v<Ports> && is_stream_port_v<Ports> &&
     std::is_same_v<typename PortTopic<Ports>::type, Topic>) ||
    ...);
}

template <typename Topic, typename... Ports>
constexpr bool topic_out_is_stream()
{
  return (
    (is_out_port_v<Ports> && is_stream_port_v<Ports> &&
     std::is_same_v<typename PortTopic<Ports>::type, Topic>) ||
    ...);
}

template <typename Topic, typename... Ports>
constexpr bool topic_pair_ok()
{
  constexpr std::size_t n_in = count_in_topic<Topic, Ports...>();
  constexpr std::size_t n_out = count_out_topic<Topic, Ports...>();
  static_assert(n_in == 1 && n_out == 1, "check_application Topic 必须 1-1");
  static_assert(
    topic_in_is_stream<Topic, Ports...>() == topic_out_is_stream<Topic, Ports...>(),
    "check_application 同一 Topic 两端必须同种：OutPort 配 InPort，或 ResponsePort 配 RequestPort");
  using InT = std::decay_t<decltype(payload_if_topic<Topic, Ports...>())>;
  // 上面取到的是 pack 里第一个匹配该 Topic 的端口载荷；再要求所有匹配端口载荷相同
  static_assert(
    ((std::is_same_v<typename PortTopic<Ports>::type, Topic>
        ? std::is_same_v<typename PortPayload<Ports>::type, InT>
        : true) &&
     ...),
    "check_application 同一 Topic 的 Type 必须相同");
  return true;
}

template <typename... Ports>
constexpr bool all_topics_1to1()
{
  if constexpr (sizeof...(Ports) == 0) {
    return true;
  } else {
    return (topic_pair_ok<typename PortTopic<Ports>::type, Ports...>() && ...);
  }
}

template <typename Tuple>
struct AppFromTuple;

template <typename... Ports>
struct AppFromTuple<std::tuple<Ports...>>
{
  static constexpr bool value = all_topics_1to1<Ports...>();
};

template <typename T, typename = void>
struct has_ports_tuple : std::false_type
{};

template <typename T>
struct has_ports_tuple<T, std::void_t<typename T::PortsTuple>> : std::true_type
{};

template <typename T, typename = void>
struct has_trigger_and_ports : std::false_type
{};

template <typename T>
struct has_trigger_and_ports<T, std::void_t<typename T::TriggerType, typename T::PortsTuple>>
  : std::true_type
{};

template <typename... Ports>
constexpr bool unique_from_tuple(std::tuple<Ports...> *)
{
  return ports_unique<Ports...>();
}

template <typename Comp>
constexpr bool check_app_component()
{
  static_assert(has_ports_tuple<Comp>::value, "check_application 需要 PortsTuple");
  if constexpr (has_trigger_and_ports<Comp>::value) {
    return check_module<Comp>();
  } else {
    using Tuple = typename Comp::PortsTuple;
    static_assert(
      unique_from_tuple(static_cast<Tuple *>(nullptr)), "同一组件内 Topic 不能重复");
    return true;
  }
}

}  // namespace check_detail

/// 从带 `PortsTuple` 的组件（Module / Router / Device）收齐端口，按 Topic 必须恰好一对且 Type 相同。
/// @tparam Comps 用户模块、Router、Device 类型列表
/// @return 恒为 true；一对多 / 多对一 / 缺对端 / 类型不一致则编译失败
template <typename... Comps>
constexpr bool check_application()
{
  static_assert(
    (check_detail::check_app_component<Comps>() && ... && true),
    "check_application 含非法组件");
  using All = decltype(std::tuple_cat(std::declval<typename Comps::PortsTuple>()...));
  return check_detail::AppFromTuple<All>::value;
}

}  // namespace tact

#endif  // TACT_CORE_CHECK_CHECK_APPLICATION_HPP
