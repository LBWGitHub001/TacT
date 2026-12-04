#ifndef TACT_CORE_PLUGIN_ENABLE_TRIGGER_HPP
#define TACT_CORE_PLUGIN_ENABLE_TRIGGER_HPP

#include "framework/core/check/check_trigger.hpp"
#include "framework/core/plugin/iplugin.hpp"

namespace tact
{

/// 本组件可执行。公开继承四种 Trigger 之一，wait / notify 在组件上。
///
/// InputTrigger 的 wait 转到 Derived 的 wait_for_input（唯一 InPort 门铃）。
/// SignalTrigger 的 wait / notify / request_stop 在基类上，可跨线程。
/// SelfTrigger / ContinuationTrigger 的 wait 为空操作。Timer 派生覆盖 wait。
///
/// @tparam Derived 完整组件（CRTP，通常是 Module）
/// @tparam Trig 四种 Trigger 之一
template <typename Derived, typename Trig>
class enable_trigger : public trigger_capability, public Trig
{
  static_assert(check_trigger<Trig>(), "Trig 必须是四种 Trigger 之一");

 public:
  using TriggerType = Trig;
};

/// InputTrigger：wait 盯唯一 InPort 的 generation。
template <typename Derived>
class enable_trigger<Derived, InputTrigger> : public trigger_capability, public InputTrigger
{
 public:
  using TriggerType = InputTrigger;

  /// 等到输入门铃更新，或 request_stop。
  void wait() { static_cast<Derived &>(*this).wait_for_input(); }

  /// 停机并叫醒端口上的 wait。
  void request_stop()
  {
    InputTrigger::request_stop();
    static_cast<Derived &>(*this).request_port_stop();
  }
};

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_ENABLE_TRIGGER_HPP
