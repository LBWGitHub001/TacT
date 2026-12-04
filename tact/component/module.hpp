#ifndef TACT_COMPONENT_MODULE_HPP
#define TACT_COMPONENT_MODULE_HPP

#include <type_traits>

#include "tact/core/check/check_module.hpp"
#include "tact/core/plugin/enable_bus.hpp"
#include "tact/core/plugin/enable_memory.hpp"
#include "tact/core/plugin/enable_port.hpp"
#include "tact/core/plugin/enable_thread.hpp"
#include "tact/core/plugin/enable_trigger.hpp"
#include "tact/core/plugin/plugin.hpp"
#include "tact/component/application.hpp"
#include "tact/port/ports.hpp"

namespace tact
{
namespace module_detail
{

struct no_thread
{};

template <typename Trig>
using thread_mixin = std::conditional_t<
  std::is_same_v<Trig, ContinuationTrigger>,
  no_thread,
  enable_thread>;

}  // namespace module_detail

/// Module 层组件：Port + Trigger + 模块 Memory + GlobalBus + LocalBus。
///
/// 仍是 Plugin。构造收上层。run 无 Port 参数。调用 mixin 函数必须写
/// `this->Trigger::` / `this->Port::` / `this->GlobalAccess::` / `this->LocalAccess::`。
/// 默认混入 `enable_thread`；`ContinuationTrigger` 不混，不占内核线程。
///
/// @tparam Parent 上层组件（通常是 Application）
/// @tparam Trig 契约 Trigger，或带 DriveTopic 的预设（如 InputTrigger<Topic>）
/// @tparam Ports InPort / OutPort 列表
template <typename Parent, typename Trig, typename... Ports>
class Module : public Plugin<
                 Parent,
                 layer::Module,
                 enable_trigger<Module<Parent, Trig, Ports...>, Trig>,
                 enable_port<Ports...>,
                 enable_memory<Local>,
                 enable_bus<Module<Parent, Trig, Ports...>, Global>,
                 enable_bus<Module<Parent, Trig, Ports...>, Local>,
                 module_detail::thread_mixin<Trig>>
{
  static_assert(check_detail::module_pack_ok<Trig, Ports...>(), "Module 契约不满足");

  using Base = Plugin<
    Parent,
    layer::Module,
    enable_trigger<Module<Parent, Trig, Ports...>, Trig>,
    enable_port<Ports...>,
    enable_memory<Local>,
    enable_bus<Module<Parent, Trig, Ports...>, Global>,
    enable_bus<Module<Parent, Trig, Ports...>, Local>,
    module_detail::thread_mixin<Trig>>;

 public:
  /// 本 Module 的 Trigger。`wait` / `period` / `notify` 必须写 `this->Trigger::`。
  using Trigger = Trig;
  using TriggerType = Trigger;
  /// 端口 mixin。`get` / `send` 必须写 `this->Port::`。
  using Port = enable_port<Ports...>;
  using PortsTuple = typename Port::PortsTuple;
  using TriggerBase = enable_trigger<Module<Parent, Trig, Ports...>, Trig>;
  /// GlobalBus 能力。`CreateGlobalBus` 必须写 `this->GlobalAccess::`。
  using GlobalAccess = enable_bus<Module<Parent, Trig, Ports...>, Global>;
  /// LocalBus 能力。`CreateLocalBus` 必须写 `this->LocalAccess::`。
  using LocalAccess = enable_bus<Module<Parent, Trig, Ports...>, Local>;

  /// @param parent 直接上层
  explicit Module(Parent & parent) : Base(parent)
  {
    // mixin 端口构造时 parent_ 还没赋值，必须在基类构造完成后才登记。
    this->Port::install_ports(this->highest());
  }
  Module(const Module &) = delete;
  Module & operator=(const Module &) = delete;

  /// 一拍：只调用户 `run()`。Stage 仍由 `run()` 内部使用，不在这里递归。
  void spin_once() override { this->run(); }

  /// 与 TaskLoop 相同：`wait` → `run`，直到 Trigger `request_stop`。
  /// SelfTrigger 的 wait 为空；若 `run()` 自己不阻塞会空转。
  void spin() override
  {
    while (!this->TriggerBase::stopped()) {
      // wait 在 enable_trigger 上：带 DriveTopic 时转到 wait_for_input，
      // 不能写 Trigger::wait()，那会落到 ITrigger 空操作。
      this->TriggerBase::wait();
      if (this->TriggerBase::stopped()) {
        break;
      }
      this->run();
    }
  }

  /// 先叫醒 Trigger 上的 wait，再递归停子 Stage。
  ///
  /// 同时覆盖 IPlugin 与 ITrigger 两侧的 `request_stop`，避免调用处二义。
  void request_stop() override
  {
    TriggerBase::request_stop();
    IPlugin::request_stop();
  }

 protected:
  const char * trigger_name() const override
  {
    return trigger_label(static_cast<Trig *>(nullptr));
  }

  void collect_ports(std::vector<plugin_detail::PortInfo> & out) const override
  {
    Port::collect_ports(out);
  }

 private:
  static const char * trigger_label(SelfTrigger *) { return "SelfTrigger"; }
  static const char * trigger_label(ContinuationTrigger *) { return "ContinuationTrigger"; }
  static const char * trigger_label(SignalTrigger *) { return "SignalTrigger"; }

  template <typename T>
  static std::enable_if_t<has_drive_topic_v<T>, const char *> trigger_label(T *)
  {
    return "InputTrigger";
  }
};

/// Stage 层组件：仅两种 enable_bus，向父组件追溯。
///
/// 无 Port、无 Trigger、无自己的 Memory 能力。
///
/// @tparam Parent 父组件类型（通常是 Module）
template <typename Parent>
class Stage : public Plugin<
                Parent,
                layer::Stage,
                enable_bus<Stage<Parent>, Global>,
                enable_bus<Stage<Parent>, Local>>
{
  using Base = Plugin<
    Parent,
    layer::Stage,
    enable_bus<Stage<Parent>, Global>,
    enable_bus<Stage<Parent>, Local>>;

 public:
  /// GlobalBus 能力。`CreateGlobalBus` 必须写 `this->GlobalAccess::`。
  using GlobalAccess = enable_bus<Stage<Parent>, Global>;
  /// LocalBus 能力。`CreateLocalBus` 必须写 `this->LocalAccess::`。
  using LocalAccess = enable_bus<Stage<Parent>, Local>;

  /// @param parent 父组件
  explicit Stage(Parent & parent) : Base(parent) {}
  Stage(const Stage &) = delete;
  Stage & operator=(const Stage &) = delete;
};

}  // namespace tact

#endif  // TACT_COMPONENT_MODULE_HPP
