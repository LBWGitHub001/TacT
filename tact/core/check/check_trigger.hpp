#ifndef TACT_CORE_CHECK_CHECK_TRIGGER_HPP
#define TACT_CORE_CHECK_CHECK_TRIGGER_HPP

#include <type_traits>

#include "tact/core/trigger/triggers.hpp"

namespace tact
{

template <typename T, typename = void>
struct has_drive_topic : std::false_type
{};

template <typename T>
struct has_drive_topic<T, std::void_t<typename T::DriveTopic>> : std::true_type
{};

template <typename T>
constexpr bool has_drive_topic_v = has_drive_topic<T>::value;

/// @tparam Trig 候选触发类型
/// @return 是否为 core 契约 Trigger，或带 DriveTopic 的预设/自定义 Trigger
template <typename Trig>
constexpr bool is_trigger_v =
  std::is_base_of_v<SelfTrigger, Trig> || std::is_base_of_v<ContinuationTrigger, Trig> ||
  std::is_base_of_v<SignalTrigger, Trig> || has_drive_topic_v<Trig>;

/// 编译期检查 Trig 必须是契约 Trigger 或其派生，或带 DriveTopic。
/// @tparam Trig Module 的第一模板参数
/// @return 恒为 true；失败则 static_assert
template <typename Trig>
constexpr bool check_trigger()
{
  static_assert(is_trigger_v<Trig>, "Trig 必须是四种 Trigger 之一");
  return true;
}

}  // namespace tact

#endif  // TACT_CORE_CHECK_CHECK_TRIGGER_HPP
