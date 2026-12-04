#ifndef TACT_COMPONENT_PARAMETER_HPP
#define TACT_COMPONENT_PARAMETER_HPP

#include "tact/component/initial.hpp"

namespace tact
{

/// 参数组件。`Initial` 的一种：在 `init()` 里把初值装进 GlobalBus。
///
/// 不是 Module：无 Port、无 Trigger、不占线程。`run()` / `spin()` 为空。
/// 建议声明在消费者之前，init 先填后绑。
///
/// 程序里直接给值用 `publish<Type, Topic>(value)`。从 YAML 载入用
/// `ParaServer`（`Parameter` 的一种，需要 `tact::yaml`）。
///
/// @tparam Parent 通常是 Application
template <typename Parent>
class Parameter : public Initial<Parent>
{
  using Base = Initial<Parent>;

 public:
  /// GlobalBus 能力。`init()` 里 `CREATE_GLOBAL_BUS(slot)`，或 `this->GlobalAccess::CreateGlobalBus`。
  using GlobalAccess = typename Base::GlobalAccess;

  /// @param parent 装配根
  explicit Parameter(Parent & parent) : Base(parent) {}

  /// 把一份参数写入 GlobalBus 初值槽。
  ///
  /// 即 `init_memory`。派生类在 `init()` 里调。
  ///
  /// @tparam Type 参数结构体
  /// @tparam Topic 这份参数的 Topic
  /// @param value 初值
  /// @return 该槽的 GlobalBus
  template <typename Type, typename Topic>
  GlobalBus<Type, Topic> & publish(Type value)
  {
    return this->template init_memory<Type, Topic>(std::move(value));
  }
};

}  // namespace tact

#endif  // TACT_COMPONENT_PARAMETER_HPP
