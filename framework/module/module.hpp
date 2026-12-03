#ifndef REFACTOR_FRAMEWORK_MODULE_MODULE_HPP
#define REFACTOR_FRAMEWORK_MODULE_MODULE_HPP

#include <type_traits>

#include "framework/check/check_module.hpp"
#include "framework/plugin/enable_bus.hpp"
#include "framework/plugin/enable_memory.hpp"
#include "framework/plugin/enable_port.hpp"
#include "framework/plugin/enable_trigger.hpp"
#include "framework/plugin/plugin.hpp"

namespace refactor
{

/// Module 层组件：Port + Trigger + 模块 Memory + GlobalBus + LocalBus。
///
/// 仍是 Plugin。构造收上层。run 无 Port 参数，用继承的 get / send。
///
/// @tparam Parent 上层组件（通常是 Application）
/// @tparam Trig 四种 Trigger 之一
/// @tparam Ports InPort / OutPort 列表
template <typename Parent, typename Trig, typename... Ports>
class Module : public Plugin<
                 Parent,
                 layer::Module,
                 enable_trigger<Module<Parent, Trig, Ports...>, Trig>,
                 enable_port<Ports...>,
                 enable_memory<Local>,
                 enable_bus<Module<Parent, Trig, Ports...>, Global>,
                 enable_bus<Module<Parent, Trig, Ports...>, Local>>
{
  static_assert(check_detail::module_pack_ok<Trig, Ports...>(), "Module 契约不满足");

  using Base = Plugin<
    Parent,
    layer::Module,
    enable_trigger<Module<Parent, Trig, Ports...>, Trig>,
    enable_port<Ports...>,
    enable_memory<Local>,
    enable_bus<Module<Parent, Trig, Ports...>, Global>,
    enable_bus<Module<Parent, Trig, Ports...>, Local>>;

 public:
  using TriggerType = Trig;
  using PortsTuple = typename enable_port<Ports...>::PortsTuple;
  using TriggerBase = enable_trigger<Module<Parent, Trig, Ports...>, Trig>;

  /// @param parent 直接上层
  explicit Module(Parent & parent) : Base(parent)
  {
    // mixin 端口构造时 parent_ 还没赋值，必须在基类构造完成后才登记。
    this->install_ports(this->highest());
  }
  Module(const Module &) = delete;
  Module & operator=(const Module &) = delete;

  /// 一拍：只调用户 `run()`。Stage 仍由 `run()` 内部使用，不在这里递归。
  void spin_once() override { this->run(); }

  /// 与 TaskLoop 相同：`wait` → `run`，直到 Trigger `request_stop`。
  /// SelfTrigger 的 wait 为空；若 `run()` 自己不阻塞会空转。
  void spin() override
  {
    while (!this->stopped()) {
      this->wait();
      if (this->stopped()) {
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
  /// 接续不占自己的内核线程，由上游同线程调用 `run`。
  bool owns_thread() const override
  {
    return !std::is_same_v<Trig, ContinuationTrigger>;
  }

  const char * trigger_name() const override
  {
    return trigger_label(static_cast<Trig *>(nullptr));
  }

  void collect_ports(std::vector<plugin_detail::PortInfo> & out) const override
  {
    enable_port<Ports...>::collect_ports(out);
  }

 private:
  static const char * trigger_label(SelfTrigger *) { return "SelfTrigger"; }
  static const char * trigger_label(InputTrigger *) { return "InputTrigger"; }
  static const char * trigger_label(ContinuationTrigger *) { return "ContinuationTrigger"; }
  static const char * trigger_label(SignalTrigger *) { return "SignalTrigger"; }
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
  /// @param parent 父组件
  explicit Stage(Parent & parent) : Base(parent) {}
  Stage(const Stage &) = delete;
  Stage & operator=(const Stage &) = delete;
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_MODULE_MODULE_HPP
