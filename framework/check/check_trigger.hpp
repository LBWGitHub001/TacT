#ifndef REFACTOR_FRAMEWORK_CHECK_CHECK_TRIGGER_HPP
#define REFACTOR_FRAMEWORK_CHECK_CHECK_TRIGGER_HPP

#include <type_traits>

#include "framework/trigger/triggers.hpp"

namespace refactor
{

/// @tparam Trig 候选触发类型
/// @return 是否为四种 Trigger 或其派生
template <typename Trig>
constexpr bool is_trigger_v =
  std::is_base_of_v<SelfTrigger, Trig> || std::is_base_of_v<InputTrigger, Trig> ||
  std::is_base_of_v<ContinuationTrigger, Trig> || std::is_base_of_v<SignalTrigger, Trig>;

/// 编译期检查 Trig 必须是四种 Trigger 或其派生。
/// @tparam Trig Module 的第一模板参数
/// @return 恒为 true；失败则 static_assert
template <typename Trig>
constexpr bool check_trigger()
{
  static_assert(is_trigger_v<Trig>, "Trig 必须是四种 Trigger 之一");
  return true;
}

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_CHECK_CHECK_TRIGGER_HPP
