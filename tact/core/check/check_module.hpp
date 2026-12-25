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

template <typename Drive, typename... Ports>
constexpr bool check_single_drive_topic()
{
  if constexpr (!has_in_topic<Drive, Ports...>()) {
    constexpr bool as_out = (
      (is_out_port_v<Ports> && std::is_same_v<typename PortTopic<Ports>::type, Drive>) || ...);
    if constexpr (as_out) {
      static_assert(!as_out, "[TACT-E2003] Listen 指向输出端");
    } else {
      static_assert(as_out, "[TACT-E2002] Listen 指定的名字在本组件不存在");
    }
    return false;
  }
  return true;
}

template <typename Tuple, typename... Ports>
struct CheckDriveTopicsTuple;

template <typename... Drives, typename... Ports>
struct CheckDriveTopicsTuple<std::tuple<Drives...>, Ports...>
{
  static constexpr bool value = (check_single_drive_topic<Drives, Ports...>() && ...);
};

template <typename Trig, typename... Ports>
constexpr bool module_pack_ok()
{
  static_assert(check_trigger<Trig>(), "[TACT-E2001] 类型不满足触发器契约");
  static_assert((is_port_v<Ports> && ... && true), "Ports 必须是端口类型");
  static_assert(ports_unique<Ports...>(), "[TACT-E1007] 同一组件重复声明 Topic");
  if constexpr (has_drive_topic_v<Trig>) {
    (void)check_single_drive_topic<typename Trig::DriveTopic, Ports...>();
  } else if constexpr (has_drive_topics_v<Trig>) {
    (void)CheckDriveTopicsTuple<typename Trig::DriveTopics, Ports...>::value;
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
