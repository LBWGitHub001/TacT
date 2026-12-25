#ifndef TACT_CORE_CHECK_CHECK_WAIT_HPP
#define TACT_CORE_CHECK_CHECK_WAIT_HPP

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

#include "tact/core/check/check_trigger.hpp"
#include "tact/core/check/port_traits.hpp"
#include "tact/core/trigger/triggers.hpp"

namespace tact
{
namespace check_detail
{

template <typename Topic, typename... Ports>
constexpr bool pack_has_out()
{
  return (
    (is_out_port_v<Ports> && std::is_same_v<typename PortTopic<Ports>::type, Topic>) || ...);
}

template <typename T, typename = void>
struct wait_has_ports : std::false_type
{};

template <typename T>
struct wait_has_ports<T, std::void_t<typename T::PortsTuple>> : std::true_type
{};

template <typename Topic, typename Tuple>
constexpr bool tuple_has_out(Tuple *);

template <typename Topic, typename... Ports>
constexpr bool tuple_has_out(std::tuple<Ports...> *)
{
  return pack_has_out<Topic, Ports...>();
}

template <typename Comp, typename = void>
struct comp_drive : std::false_type
{
  using type = void;
};

template <typename Comp>
struct comp_drive<Comp, std::void_t<typename Comp::TriggerType>>
{
  static constexpr bool value = has_drive_topic_v<typename Comp::TriggerType>;
  using type = std::conditional_t<
    has_drive_topic_v<typename Comp::TriggerType>,
    typename Comp::TriggerType::DriveTopic,
    void>;
};

template <typename Comp, typename = void>
struct event_source : std::true_type
{};

template <typename Comp>
struct event_source<Comp, std::void_t<typename Comp::TriggerType>>
{
  using Trig = typename Comp::TriggerType;
  // Explicit seeds are verified against actual generations at init().
  static constexpr bool value = [] {
    if constexpr (requires { typename std::bool_constant<Comp::initial_event>; }) {
      if (Comp::initial_event) return true;
    }
    return !has_drive_topic_v<Trig> && !has_drive_topics_v<Trig>;
  }();
};

template <typename Drive, typename Producer>
constexpr bool producer_has_out_topic()
{
  if constexpr (!wait_has_ports<Producer>::value) {
    return false;
  } else {
    using Tuple = typename Producer::PortsTuple;
    return tuple_has_out<Drive>(static_cast<Tuple *>(nullptr));
  }
}

template <typename Waiter, typename Producer>
constexpr bool waits_on_producer()
{
  if constexpr (!comp_drive<Waiter>::value) {
    return false;
  } else {
    return producer_has_out_topic<typename comp_drive<Waiter>::type, Producer>();
  }
}

template <typename Tuple, std::size_t W, std::size_t Depth>
constexpr bool reaches_source();

template <typename Tuple, typename Drive, std::size_t W, std::size_t Depth, std::size_t... P>
constexpr bool topic_reaches_source_from(std::index_sequence<P...>)
{
  return (
    (producer_has_out_topic<Drive, std::tuple_element_t<P, Tuple>>() && P != W
       ? reaches_source<Tuple, P, Depth - 1>()
       : false) ||
    ...);
}

template <typename Tuple, typename DrivesTuple, bool WaitAll, std::size_t W, std::size_t Depth>
struct MultiDriveReaches;

template <typename Tuple, typename... Drives, bool WaitAll, std::size_t W, std::size_t Depth>
struct MultiDriveReaches<Tuple, std::tuple<Drives...>, WaitAll, W, Depth>
{
  static constexpr std::size_t n = std::tuple_size_v<Tuple>;
  static consteval bool eval()
  {
    if constexpr (WaitAll) {
      return (topic_reaches_source_from<Tuple, Drives, W, Depth>(std::make_index_sequence<n>{}) && ...);
    } else {
      return (topic_reaches_source_from<Tuple, Drives, W, Depth>(std::make_index_sequence<n>{}) || ...);
    }
  }
};

template <typename Tuple, std::size_t W, std::size_t Depth, std::size_t... P>
constexpr bool reaches_source_from(std::index_sequence<P...>)
{
  using Waiter = std::tuple_element_t<W, Tuple>;
  if constexpr (event_source<Waiter>::value) {
    return true;
  } else if constexpr (Depth == 0) {
    return false;
  } else if constexpr (requires { typename Waiter::TriggerType::DriveTopics; }) {
    using Trig = typename Waiter::TriggerType;
    return MultiDriveReaches<Tuple, typename Trig::DriveTopics, Trig::wait_all, W, Depth>::eval();
  } else {
    return (
      (waits_on_producer<Waiter, std::tuple_element_t<P, Tuple>>() && P != W
         ? reaches_source<Tuple, P, Depth - 1>()
         : false) ||
      ...);
  }
}

template <typename Tuple, std::size_t W, std::size_t Depth>
constexpr bool reaches_source()
{
  constexpr std::size_t n = std::tuple_size_v<Tuple>;
  return reaches_source_from<Tuple, W, Depth>(std::make_index_sequence<n>{});
}

template <typename Tuple, std::size_t... I>
constexpr bool wait_graph_ok_impl(std::index_sequence<I...>)
{
  constexpr std::size_t n = sizeof...(I);
  return (reaches_source<Tuple, I, n>() && ...);
}

template <typename... Comps>
constexpr bool wait_graph_ok()
{
  if constexpr (sizeof...(Comps) == 0) {
    return true;
  } else {
    using Tuple = std::tuple<Comps...>;
    return wait_graph_ok_impl<Tuple>(std::index_sequence_for<Comps...>{});
  }
}

}  // namespace check_detail

template <typename... Comps>
constexpr bool check_wait_graph()
{
  static_assert(
    check_detail::wait_graph_ok<Comps...>(),
    "[TACT-E6001] 封闭的等待链没有可达的首个事件");
  return true;
}

}  // namespace tact

#endif  // TACT_CORE_CHECK_CHECK_WAIT_HPP
