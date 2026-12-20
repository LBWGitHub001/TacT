#ifndef TACT_COMPONENT_DATA_SELECTOR_HPP
#define TACT_COMPONENT_DATA_SELECTOR_HPP

#include <cstddef>
#include <utility>

#include "tact/component/router.hpp"
#include "tact/port/in_port.hpp"
#include "tact/port/out_port.hpp"

namespace tact
{

/// DataSelector 控制载荷。index 对应第 i 个 InTopic。空槽当作 0。
struct SelectorControl
{
  std::size_t index{0};
};

/// 端口合并。控制口是语义 Input；多路原始数据 In 合成一路 Out。
///
/// 不是 Module，不占线程。`run` 由 `spin_once` 或某个 Module 同步调用。
///
/// @tparam Parent 上层（通常是 Application）
/// @tparam Type 数据载荷
/// @tparam OutTopic 合并输出 Topic
/// @tparam CtrlTopic 控制线 Topic
/// @tparam InTopics 原始数据 Topic
template <
  typename Parent,
  typename Type,
  typename OutTopic,
  typename CtrlTopic,
  typename... InTopics>
class DataSelector : public Router<
                       Parent,
                       InPort<SelectorControl, CtrlTopic>,
                       InPort<Type, InTopics>...,
                       OutPort<Type, OutTopic>>
{
  static_assert(sizeof...(InTopics) >= 1, "DataSelector 至少一路原始数据");

  using Base = Router<
    Parent,
    InPort<SelectorControl, CtrlTopic>,
    InPort<Type, InTopics>...,
    OutPort<Type, OutTopic>>;

 public:
  using typename Base::Port;
  using Base::Base;

  void run() final
  {
    DataHandle<Type> h = pick();
    if (h) {
      this->Port::template send<OutTopic>(h);
    }
  }

 private:
  /// 诊断时保留 DataSelector 角色，即使业务类改名也能识别。
  const char * view_role() const override { return "DataSelector"; }

  DataHandle<Type> pick() const
  {
    const SelectorControl * c = this->Port::template get<CtrlTopic>();
    const std::size_t index = c != nullptr ? c->index : 0;
    return pick_at(index, std::index_sequence_for<InTopics...>{});
  }

  template <std::size_t... I>
  DataHandle<Type> pick_at(std::size_t index, std::index_sequence<I...>) const
  {
    DataHandle<Type> result;
    (void)((I == index && (result = this->Port::template handle<InTopics>(), true)) || ...);
    return result;
  }
};

}  // namespace tact

#endif  // TACT_COMPONENT_DATA_SELECTOR_HPP
