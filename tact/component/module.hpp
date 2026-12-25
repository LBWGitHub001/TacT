#ifndef TACT_COMPONENT_MODULE_HPP
#define TACT_COMPONENT_MODULE_HPP

#include "tact/core/check/check_module.hpp"
#include "tact/core/plugin/dependencies.hpp"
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

/// Module 层组件：Port + Trigger + 模块 Memory + GlobalBus + LocalBus。
///
/// 仍是 Plugin。构造收上层。run 无 Port 参数。普通业务类可直接 `get` / `send` /
/// `InitBus`。一律混入 `enable_thread`。Module 内过程是 Process，由 `run()` 同步调用。
///
/// @tparam Parent 上层组件（通常是 Application）
/// @tparam Trig 契约 Trigger，或带 DriveTopic 的预设（如 InputTrigger<Topic>）
/// @tparam Ports InPort / OutPort 列表
template <typename Parent, typename Trig, typename... Ports>
class Module : public Plugin<
                 Parent,
                 layer::Module,
                 enable_trigger<Module<Parent, Trig, Ports...>, Trig>,
                 typename assembly_detail::ModulePorts<Ports...>::Port,
                 enable_memory<Local>,
                 enable_bus<Module<Parent, Trig, Ports...>, Global>,
                 enable_bus<Module<Parent, Trig, Ports...>, Local>,
                 enable_thread>,
               public assembly_detail::ModuleAccess<Ports...>,
               public enable_bus_init<Module<Parent, Trig, Ports...>>
{
  static_assert(assembly_detail::ModulePorts<Ports...>::template check<Trig>(), "Module 契约不满足");

  using Base = Plugin<
    Parent,
    layer::Module,
    enable_trigger<Module<Parent, Trig, Ports...>, Trig>,
    typename assembly_detail::ModulePorts<Ports...>::Port,
    enable_memory<Local>,
    enable_bus<Module<Parent, Trig, Ports...>, Global>,
    enable_bus<Module<Parent, Trig, Ports...>, Local>,
    enable_thread>;

 public:
  /// 本 Module 的 Trigger。`wait` / `period` / `notify` 必须写 `this->Trigger::`。
  using Trigger = Trig;
  using TriggerType = Trigger;
  using Port = typename assembly_detail::ModulePorts<Ports...>::Port;
  using PortsTuple = typename Port::PortsTuple;
  using TriggerBase = enable_trigger<Module<Parent, Trig, Ports...>, Trig>;
  using GlobalAccess = enable_bus<Module<Parent, Trig, Ports...>, Global>;
  using LocalAccess = enable_bus<Module<Parent, Trig, Ports...>, Local>;
  using Port::consume;
  using Port::consume_handle;
  using Port::deliver;
  using Port::get;
  using Port::handle;
  using Port::has_subscriber;
  using Port::peek;
  using Port::peek_handle;
  using Port::send;
  using Port::take;
  using enable_bus_init<Module<Parent, Trig, Ports...>>::InitBus;
  using enable_bus_init<Module<Parent, Trig, Ports...>>::initParam;
  using enable_bus_init<Module<Parent, Trig, Ports...>>::initTransform;

  /// @param parent 直接上层
  explicit Module(Parent & parent) : Base(parent)
  {
    static_assert(
      !std::is_same_v<typename Parent::LayerType, layer::Process>,
      "[TACT-E3002] Module 挂载层级非法");
    // mixin 端口构造时 parent_ 还没赋值，必须在基类构造完成后才登记。
    this->Port::install_ports(this->highest());
    if constexpr (has_drive_topics_v<Trig> && valid_drive) {
      this->TriggerBase::bind_drive_doorbells();
    }
  }
  Module(const Module &) = delete;
  Module & operator=(const Module &) = delete;

  /// 一拍：只调用户 `run()`。Process 仍由 `run()` 内部使用，不在这里递归。
  void spin_once() override
  {
    this->ensure_inited();
    this->run();
  }

  /// 与 TaskLoop 相同：`wait` → `run`，直到 Trigger `request_stop`。
  /// SelfTrigger 的 wait 为空；若 `run()` 自己不阻塞会空转。
  void spin() override
  {
    this->ensure_inited();
#if !defined(TACT_DIAGNOSTICS_OFF)
    const auto & policy = this->project_policy();
    unsigned overruns = 0;
#endif
    while (!this->TriggerBase::stopped()) {
      // wait 在 enable_trigger 上：带 DriveTopic 时转到 wait_for_input，
      // 不能写 Trigger::wait()，那会落到 ITrigger 空操作。
      if constexpr (valid_drive) this->TriggerBase::wait();
      if (this->TriggerBase::stopped()) {
        break;
      }
#if !defined(TACT_DIAGNOSTICS_OFF)
      if (policy.run_budget.count() > 0) {
        const auto start = std::chrono::steady_clock::now();
        this->run();
        if (std::chrono::steady_clock::now() - start <= policy.run_budget) {
          overruns = 0;
        } else if (overruns < 3 && ++overruns == 3) {
          this->report_warning(policy, diag::W2002, "run 连续三次超过 run_budget");
        }
        continue;
      }
#endif
      this->run();
    }
  }

  /// 先叫醒触发和端口上的等待，再递归停子 Process。
  ///
  /// 同时覆盖 IPlugin 与 ITrigger 两侧的 `request_stop`，避免调用处二义。
  void request_stop() override
  {
    TriggerBase::request_stop();
    Port::request_port_stop();
    IPlugin::request_stop();
  }

 protected:
  const std::type_info * pending_input() const override
  {
    if constexpr (has_drive_topic_v<Trig> && valid_drive) {
      if (this->TriggerBase::input_generation() == 0) return &typeid(typename Trig::DriveTopic);
    } else if constexpr (has_drive_topics_v<Trig> && valid_drive) {
      return this->TriggerBase::pending_drive_topic();
    }
    return nullptr;
  }

  void check_budget(const diag::Policy & policy) const override
  {
    if constexpr (requires { std::chrono::duration_cast<std::chrono::nanoseconds>(Trig::period()); }) {
      if (Trig::period() < policy.min_period)
        this->report_warning(policy, diag::W1004, "Timer 周期低于 min_period");
    }
  }

  const char * trigger_name() const override
  {
    return trigger_label(static_cast<Trig *>(nullptr));
  }

  void collect_ports(std::vector<plugin_detail::PortInfo> & out) const override
  {
    Port::collect_ports(out);
  }

 private:
  template <typename Tuple>
  static constexpr bool all_inputs(Tuple *);

  template <typename... Ts>
  static constexpr bool all_inputs(std::tuple<Ts...> *)
  {
    return (assembly_detail::ModulePorts<Ports...>::template has_input<Ts>() && ...);
  }

  // module_pack_ok already diagnoses invalid Listen declarations. Avoid
  // instantiating two additional port queries for the same bad input.
  static constexpr bool valid_drive = [] {
    if constexpr (has_drive_topic_v<Trig>)
      return assembly_detail::ModulePorts<Ports...>::template has_input<typename Trig::DriveTopic>();
    else if constexpr (has_drive_topics_v<Trig>)
      return all_inputs(static_cast<typename Trig::DriveTopics *>(nullptr));
    return true;
  }();

  static const char * trigger_label(SelfTrigger *) { return "SelfTrigger"; }
  static const char * trigger_label(SignalTrigger *) { return "SignalTrigger"; }

  template <typename T>
  static std::enable_if_t<has_drive_topic_v<T>, const char *> trigger_label(T *)
  {
    return "InputTrigger";
  }

  template <typename T>
  static std::enable_if_t<has_drive_topics_v<T> && !has_drive_topic_v<T>, const char *>
  trigger_label(T *)
  {
    return T::wait_all ? "InputAllTrigger" : "InputAnyTrigger";
  }
};

}  // namespace tact

#endif  // TACT_COMPONENT_MODULE_HPP
