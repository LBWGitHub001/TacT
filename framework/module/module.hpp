#ifndef REFACTOR_FRAMEWORK_MODULE_MODULE_HPP
#define REFACTOR_FRAMEWORK_MODULE_MODULE_HPP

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

  /// @param parent 直接上层
  explicit Module(Parent & parent) : Base(parent)
  {
    // mixin 端口构造时 parent_ 还没赋值，必须在基类构造完成后才登记。
    this->install_ports(this->highest());
  }
  Module(const Module &) = delete;
  Module & operator=(const Module &) = delete;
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
