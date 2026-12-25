#ifndef TACT_COMPONENT_INITIAL_HPP
#define TACT_COMPONENT_INITIAL_HPP

#include <tuple>

#include "tact/core/data/timestamp.hpp"
#include "tact/core/data/topic.hpp"
#include "tact/core/plugin/dependencies.hpp"
#include "tact/core/plugin/enable_bus.hpp"
#include "tact/core/plugin/plugin.hpp"

namespace tact
{

/// 一次性准备组件。无 Port、无 Trigger、无 `enable_thread`。
///
/// 只挂 Application，与 Module 不平级。只在 `init()` 执行一次：统筹公用、
/// 不好收进某一个 Module 的东西（共享 GlobalBus 建槽/填值）。
/// `run` / `spin` / `spin_once` 保持默认空；`Application::spin()` 跳过它。
///
/// 带初值的 Memory 创建（`init_memory`）只能写在本类型上。Module 用
/// `CreateGlobalBus` 绑访问口，运行期 `put` 仍可用，但不能指定初值。
///
/// @tparam Parent 上层（通常是 Application）
/// @tparam Entries 可选的 `Depends<...>` 依赖声明
template <typename Parent, typename... Entries>
class Initial : public Plugin<
                  Parent,
                  layer::Initial,
                  enable_bus<Initial<Parent, Entries...>, Global>>,
                public assembly_detail::ModuleAccess<Entries...>,
                public enable_bus_init<Initial<Parent, Entries...>>
{
  static_assert(
    std::tuple_size_v<typename assembly_detail::ModulePorts<Entries...>::Port::PortsTuple> == 0,
    "[TACT-E3005] Initial 声明不允许的运行能力");

  using Base = Plugin<Parent, layer::Initial, enable_bus<Initial<Parent, Entries...>, Global>>;

 public:
  using GlobalAccess = enable_bus<Initial<Parent, Entries...>, Global>;
  using enable_bus_init<Initial<Parent, Entries...>>::InitBus;
  using enable_bus_init<Initial<Parent, Entries...>>::initParam;
  using enable_bus_init<Initial<Parent, Entries...>>::initTransform;

  /// @param parent 装配根
  explicit Initial(Parent & parent) : Base(parent) {}
  Initial(const Initial &) = delete;
  Initial & operator=(const Initial &) = delete;

  template <typename Type, FixedString Name>
  auto & init_memory(Type value)
  {
    return init_memory<Type, Topic<Name>>(std::move(value));
  }

  /// 创建（或取得）GlobalMemory 并写入初值。仅 Initial 有此函数。
  ///
  /// 沿 `CreateGlobalBus` 建槽（若尚无），再 `put(Timestamp{0}, value)`。
  /// 最常见是读参数。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 这份量的 Topic
  /// @param value 初值
  /// @return 该槽的 GlobalBus
  template <typename Type, typename Topic>
  GlobalBus<Type, Topic> & init_memory(Type value)
  {
    GlobalBus<Type, Topic> & bus = this->GlobalAccess::template CreateGlobalBus<Type, Topic>();
    bus.put(Timestamp{0}, std::move(value));
    this->template mark_global_write<Type, Topic>();
    return bus;
  }
};

}  // namespace tact

#endif  // TACT_COMPONENT_INITIAL_HPP
