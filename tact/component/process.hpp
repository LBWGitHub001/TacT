#ifndef TACT_COMPONENT_PROCESS_HPP
#define TACT_COMPONENT_PROCESS_HPP

#include <tuple>

#include "tact/core/check/port_traits.hpp"
#include "tact/core/plugin/enable_bus.hpp"
#include "tact/core/plugin/plugin.hpp"

namespace tact
{

/// Module 内的一段过程。无 Port、无 Trigger、无 `enable_thread`。
///
/// 只挂 Module，与 Module 不平级。Bus 沿 `parent()` 追溯。由父 `Module::run()`
/// 同步调用 `run()`。`spin_once` 保持默认空，父 Module 不自动递归。
///
/// @tparam Parent 父组件（必须是 Module）
template <typename Parent>
class Process : public Plugin<
                  Parent,
                  layer::Process,
                  enable_bus<Process<Parent>, Global>,
                  enable_bus<Process<Parent>, Local>>
{
  using Base = Plugin<
    Parent,
    layer::Process,
    enable_bus<Process<Parent>, Global>,
    enable_bus<Process<Parent>, Local>>;

 public:
  /// GlobalBus 能力。`init()` 里 `CREATE_GLOBAL_BUS(slot)`，或 `this->GlobalAccess::CreateGlobalBus`。
  using GlobalAccess = enable_bus<Process<Parent>, Global>;
  /// LocalBus 能力。`init()` 里 `CREATE_LOCAL_BUS(slot)`，或 `this->LocalAccess::CreateLocalBus`。
  using LocalAccess = enable_bus<Process<Parent>, Local>;

  /// @param parent 父 Module
  explicit Process(Parent & parent) : Base(parent) {}
  Process(const Process &) = delete;
  Process & operator=(const Process &) = delete;
};

/// Process 的变体：用端口类型描述输入 / 输出，不接线、不进 PortBank。
///
/// 数据由父 Module `get` / `send` 或函数参数喂入。
///
/// @tparam Parent 父 Module
/// @tparam Ports 描述用的 InPort / OutPort 列表
template <typename Parent, typename... Ports>
class Algorithm : public Process<Parent>
{
  static_assert((check_detail::is_port_v<Ports> && ... && true), "Algorithm 描述的必须是端口类型");

 public:
  using DescribedPorts = std::tuple<Ports...>;
  using Process<Parent>::Process;
};

}  // namespace tact

#endif  // TACT_COMPONENT_PROCESS_HPP
