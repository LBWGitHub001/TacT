#ifndef TACT_COMPONENT_DATA_SELECTOR_HPP
#define TACT_COMPONENT_DATA_SELECTOR_HPP

#include <cstddef>
#include <utility>

#include "tact/component/router.hpp"
#include "tact/core/data/topic.hpp"
#include "tact/port/in_port.hpp"
#include "tact/port/out_port.hpp"

namespace tact
{

/// DataSelector 控制载荷。index 对应第 i 个入口。空槽当作 0。
struct SelectorControl
{
  std::size_t index{0};
};

/// 端口合并。控制口是语义 Input；多路原始数据 In 合成一路 Out。
template <
  typename Parent,
  typename Type,
  FixedString OutName,
  FixedString CtrlName,
  FixedString... InNames>
class DataSelector : public Router<
                       Parent,
                       InPort<SelectorControl, CtrlName>,
                       InPort<Type, InNames>...,
                       OutPort<Type, OutName>>
{
  static_assert(sizeof...(InNames) >= 1, "DataSelector 至少一路原始数据");

  using Base = Router<
    Parent,
    InPort<SelectorControl, CtrlName>,
    InPort<Type, InNames>...,
    OutPort<Type, OutName>>;

 public:
  using typename Base::Port;
  using Base::Base;

  void run() final
  {
    DataHandle<Type> h = pick();
    if (h) {
      this->template send<OutName>(h);
    }
  }

 private:
  const char * view_role() const override { return "DataSelector"; }

  DataHandle<Type> pick() const
  {
    const SelectorControl * c = this->template get<CtrlName>();
    const std::size_t index = c != nullptr ? c->index : 0;
    return pick_at(index, std::make_index_sequence<sizeof...(InNames)>{});
  }

  template <std::size_t... I>
  DataHandle<Type> pick_at(std::size_t index, std::index_sequence<I...>) const
  {
    DataHandle<Type> result;
    (void)((I == index && (result = this->template handle<InNames>(), true)) || ...);
    return result;
  }
};

}  // namespace tact

#endif  // TACT_COMPONENT_DATA_SELECTOR_HPP
