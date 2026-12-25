#ifndef TACT_CORE_CHECK_CHECK_APPLICATION_HPP
#define TACT_CORE_CHECK_CHECK_APPLICATION_HPP

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

#include "tact/core/check/check_module.hpp"
#include "tact/core/check/check_wait.hpp"
#include "tact/core/plugin/iplugin.hpp"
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

template <typename Topic, typename... Ports>
struct first_payload_of_topic
{
  using type = void;
};

template <typename Topic, typename Port, typename... Rest>
struct first_payload_of_topic<Topic, Port, Rest...>
{
  using type = std::conditional_t<
    std::is_same_v<typename PortTopic<Port>::type, Topic>,
    typename PortPayload<Port>::type,
    typename first_payload_of_topic<Topic, Rest...>::type>;
};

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
constexpr bool topic_out_is_strict()
{
  return (
    (is_out_port_v<Ports> && is_strict_out_port_v<Ports> &&
     std::is_same_v<typename PortTopic<Ports>::type, Topic>) ||
    ...);
}

template <typename Topic, typename... Ports>
constexpr bool topic_pair_ok()
{
  constexpr std::size_t n_in = count_in_topic<Topic, Ports...>();
  constexpr std::size_t n_out = count_out_topic<Topic, Ports...>();
  if constexpr (n_out > 1) {
    static_assert(n_out <= 1, "[TACT-E1003] 同一 Topic 有多个输出");
    return false;
  } else if constexpr (n_in > 1) {
    static_assert(n_in <= 1, "[TACT-E1004] 同一 Topic 有多个输入");
    return false;
  } else if constexpr (n_in == 0) {
    if constexpr (topic_out_is_strict<Topic, Ports...>()) {
      static_assert(n_in == 1, "[TACT-E1002] 输出缺少输入端");
      return false;
    } else {
      return true;
    }
  } else if constexpr (n_out == 0) {
    static_assert(n_out == 1, "[TACT-E1001] 输入缺少输出端");
    return false;
  } else {
    static_assert(
      topic_in_is_stream<Topic, Ports...>() == topic_out_is_stream<Topic, Ports...>(),
      "[TACT-E1006] 普通端口与可靠端口混接");
    using InT = typename first_payload_of_topic<Topic, Ports...>::type;
    static_assert(
      ((std::is_same_v<typename PortTopic<Ports>::type, Topic>
          ? std::is_same_v<typename PortPayload<Ports>::type, InT>
          : true) &&
       ...),
      "[TACT-E1005] 两端载荷类型不同");
    return true;
  }
}

template <typename Tuple, std::size_t I, std::size_t... J>
constexpr bool topic_unseen_before(std::index_sequence<J...>)
{
  using Topic = typename PortTopic<std::tuple_element_t<I, Tuple>>::type;
  return (
    (!std::is_same_v<
       Topic, typename PortTopic<std::tuple_element_t<J, Tuple>>::type>) &&
    ...);
}

template <typename... Ports, std::size_t... I>
constexpr bool all_topics_1to1_impl(std::index_sequence<I...>)
{
  using Tuple = std::tuple<Ports...>;
  return ((
            topic_unseen_before<Tuple, I>(std::make_index_sequence<I>{})
              ? topic_pair_ok<typename PortTopic<std::tuple_element_t<I, Tuple>>::type, Ports...>()
              : true) &&
          ...);
}

template <typename... Ports>
constexpr bool all_topics_1to1()
{
  if constexpr (sizeof...(Ports) == 0) {
    return true;
  } else {
    return all_topics_1to1_impl<Ports...>(std::index_sequence_for<Ports...>{});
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

template <typename Comp, typename = void>
struct ComponentPortsTuple
{
  using type = std::tuple<>;
};

template <typename Comp>
struct ComponentPortsTuple<Comp, std::void_t<typename Comp::PortsTuple>>
{
  using type = typename Comp::PortsTuple;
};

template <typename Comp>
using component_ports_tuple_t = typename ComponentPortsTuple<Comp>::type;

template <typename Comp>
inline constexpr bool is_valid_app_component_v =
  has_ports_tuple<Comp>::value || std::is_base_of_v<IPlugin, Comp>;

template <typename Comp>
constexpr bool check_app_component()
{
  static_assert(is_valid_app_component_v<Comp>, "check_application 需要合法 TacT 组件或 PortsTuple");
  if constexpr (!has_ports_tuple<Comp>::value) {
    return true;
  } else if constexpr (has_trigger_and_ports<Comp>::value) {
    return check_module<Comp>();
  } else {
    using Tuple = typename Comp::PortsTuple;
    static_assert(
      unique_from_tuple(static_cast<Tuple *>(nullptr)),
      "[TACT-E1007] 同一组件重复声明 Topic");
    return true;
  }
}

}  // namespace check_detail

/// 从合法组件（含无 PortsTuple 的 Initial）收齐端口，按 Topic 必须恰好一对且 Type 相同。
/// 载荷类型用纯类型推导，不要求可默认构造。
template <typename... Comps>
constexpr bool check_application()
{
  static_assert(
    (check_detail::check_app_component<Comps>() && ... && true),
    "check_application 含非法组件");
  using All = decltype(std::tuple_cat(std::declval<check_detail::component_ports_tuple_t<Comps>>()...));
  constexpr bool paired = check_detail::AppFromTuple<All>::value;
  // Invalid pairs have already issued a mandatory static_assert in topic_pair_ok.
  // Only instantiate the wait analysis after pairing succeeds.
  if constexpr (paired) check_wait_graph<Comps...>();
  return true;
}

}  // namespace tact

#endif  // TACT_CORE_CHECK_CHECK_APPLICATION_HPP
