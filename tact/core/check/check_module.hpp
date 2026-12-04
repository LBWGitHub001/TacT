#ifndef TACT_CORE_CHECK_CHECK_MODULE_HPP
#define TACT_CORE_CHECK_CHECK_MODULE_HPP

#include <cstddef>
#include <tuple>
#include <type_traits>

#include "tact/core/check/check_trigger.hpp"
#include "tact/core/check/port_traits.hpp"

namespace tact
{
namespace check_detail
{

template <typename Topic, typename... Ports>
constexpr std::size_t count_topic()
{
  return ((std::is_same_v<typename PortTopic<Ports>::type, Topic> ? 1 : 0) + ... + 0);
}

template <typename... Ports>
constexpr bool ports_unique()
{
  if constexpr (sizeof...(Ports) == 0) {
    return true;
  } else {
    return ((count_topic<typename PortTopic<Ports>::type, Ports...>() == 1) && ...);
  }
}

template <typename Topic, typename Port>
constexpr bool port_is_in_topic()
{
  if constexpr (is_in_port_v<Port>) {
    return std::is_same_v<typename PortTopic<Port>::type, Topic>;
  } else {
    return false;
  }
}

template <typename Topic, typename... Ports>
constexpr bool has_in_topic()
{
  return (port_is_in_topic<Topic, Ports>() || ... || false);
}

template <typename Trig, typename... Ports>
constexpr bool module_pack_ok()
{
  static_assert(check_trigger<Trig>(), "Trig 必须是四种 Trigger 之一");
  static_assert((is_port_v<Ports> && ... && true), "Ports 必须是 InPort 或 OutPort");
  static_assert(ports_unique<Ports...>(), "同一 Module 内 Topic 不能重复");
  if constexpr (has_drive_topic_v<Trig>) {
    static_assert(
      has_in_topic<typename Trig::DriveTopic, Ports...>(),
      "DriveTopic 必须是本 Module 的 InPort");
  }
  return true;
}

template <typename Trig, typename Tuple>
struct ModuleFromTuple;

template <typename Trig, typename... Ports>
struct ModuleFromTuple<Trig, std::tuple<Ports...>>
{
  static constexpr bool value = module_pack_ok<Trig, Ports...>();
};

}  // namespace check_detail

/// 检查用户 Module 类型。要求公开 `TriggerType` 与 `PortsTuple`。
/// @tparam Mod 用户模块
/// @return 恒为 true；失败则 static_assert
template <typename Mod>
constexpr bool check_module()
{
  return check_detail::ModuleFromTuple<typename Mod::TriggerType, typename Mod::PortsTuple>::value;
}

}  // namespace tact

#endif  // TACT_CORE_CHECK_CHECK_MODULE_HPP
