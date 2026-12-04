#ifndef TACT_CORE_PLUGIN_ENABLE_TRIGGER_HPP
#define TACT_CORE_PLUGIN_ENABLE_TRIGGER_HPP

#include <cstdint>
#include <type_traits>

#include "tact/core/check/check_trigger.hpp"
#include "tact/core/plugin/iplugin.hpp"

namespace tact
{

/// 本组件可执行。公开继承 Trig，wait / notify 在组件上。
///
/// 只有 Module 可混入（框架线程的停车位）。带 DriveTopic 的 Trig：wait
/// 转到 Derived 的 wait_for_input<DriveTopic>。SignalTrigger 的 wait /
/// notify / request_stop 在基类上，可跨线程。SelfTrigger /
/// ContinuationTrigger 的 wait 为空操作。Timer 派生覆盖 wait。
///
/// @tparam Derived 完整组件（CRTP，通常是 Module）
/// @tparam Trig 契约 Trigger，或带 DriveTopic 的预设 Trigger
template <typename Derived, typename Trig, typename Enable = void>
class enable_trigger : public trigger_capability, public Trig
{
  static_assert(check_trigger<Trig>(), "Trig 必须是四种 Trigger 之一");

 public:
  using TriggerType = Trig;
};

/// Trig 声明了 DriveTopic：wait 听该 Topic 的 InPort generation。
template <typename Derived, typename Trig>
class enable_trigger<Derived, Trig, std::void_t<typename Trig::DriveTopic>>
  : public trigger_capability, public Trig
{
  static_assert(check_trigger<Trig>(), "Trig 必须是四种 Trigger 之一");

 public:
  using TriggerType = Trig;
  using DriveTopic = typename Trig::DriveTopic;

  /// 等到 DriveTopic 门铃更新，或 request_stop。
  void wait()
  {
    static_cast<Derived &>(*this).template wait_for_input<DriveTopic>();
  }

  /// 停机并叫醒端口上的 wait。
  void request_stop()
  {
    Trig::request_stop();
    static_cast<Derived &>(*this).request_port_stop();
  }

  /// @return DriveTopic 对应 InPort 的 generation
  std::uint64_t input_generation() const
  {
    return static_cast<const Derived &>(*this).template port_generation<DriveTopic>();
  }
};

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_ENABLE_TRIGGER_HPP
