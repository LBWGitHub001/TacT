#ifndef TACT_COMPONENT_PROCESS_HPP
#define TACT_COMPONENT_PROCESS_HPP

#include <type_traits>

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
                  enable_bus<Process<Parent>, Local>>,
                public enable_bus_init<Process<Parent>>
{
  using Base = Plugin<
    Parent,
    layer::Process,
    enable_bus<Process<Parent>, Global>,
    enable_bus<Process<Parent>, Local>>;

 public:
  using GlobalAccess = enable_bus<Process<Parent>, Global>;
  using LocalAccess = enable_bus<Process<Parent>, Local>;
  using enable_bus_init<Process<Parent>>::InitBus;
  using enable_bus_init<Process<Parent>>::initParam;
  using enable_bus_init<Process<Parent>>::initTransform;

  /// @param parent 父 Module
  explicit Process(Parent & parent) : Base(parent)
  {
    static_assert(
      std::is_same_v<typename Parent::LayerType, layer::Module>,
      "[TACT-E3001] Process 的直接父组件不是 Module");
  }
  Process(const Process &) = delete;
  Process & operator=(const Process &) = delete;
};

}  // namespace tact

#endif  // TACT_COMPONENT_PROCESS_HPP
