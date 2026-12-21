#ifndef TACT_COMPONENT_DATA_FANOUT_HPP
#define TACT_COMPONENT_DATA_FANOUT_HPP

#include <cstddef>
#include <cstdint>
#include <utility>

#include "tact/component/router.hpp"
#include "tact/core/data/topic.hpp"
#include "tact/port/in_port.hpp"
#include "tact/port/out_port.hpp"

namespace tact
{

/// DataFanout 控制载荷。bit i 对应第 i 个出口。空槽当作全发。
struct FanoutControl
{
  std::uint64_t mask{~std::uint64_t{0}};
};

/// 端口分发。控制口是语义 Input；原始数据一路 In，按 mask 发到 N 路 Out。
///
/// 不是 Module，不占线程。`run` 由 `spin_once` 或某个 Module 同步调用。
template <
  typename Parent,
  typename Type,
  FixedString InName,
  FixedString CtrlName,
  FixedString... OutNames>
class DataFanout : public Router<
                     Parent,
                     InPort<FanoutControl, CtrlName>,
                     InPort<Type, InName>,
                     OutPort<Type, OutNames>...>
{
  static_assert(sizeof...(OutNames) >= 1, "DataFanout 至少一路 Out");
  static_assert(sizeof...(OutNames) <= 64, "DataFanout 最多 64 路 Out");

  using Base = Router<
    Parent,
    InPort<FanoutControl, CtrlName>,
    InPort<Type, InName>,
    OutPort<Type, OutNames>...>;

 public:
  using typename Base::Port;
  using Base::Base;

  void run() final
  {
    DataHandle<Type> h = this->template handle<InName>();
    if (!h) {
      return;
    }
    const FanoutControl * c = this->template get<CtrlName>();
    const std::uint64_t mask = c != nullptr ? c->mask : ~std::uint64_t{0};
    send_masked(mask, h, std::make_index_sequence<sizeof...(OutNames)>{});
  }

 private:
  const char * view_role() const override { return "DataFanout"; }

  template <std::size_t I, FixedString Name>
  void send_bit(std::uint64_t mask, const DataHandle<Type> & handle)
  {
    if ((mask & (std::uint64_t{1} << I)) != 0) {
      this->template send<Name>(handle);
    }
  }

  template <std::size_t... I>
  void send_masked(std::uint64_t mask, const DataHandle<Type> & handle, std::index_sequence<I...>)
  {
    (send_bit<I, OutNames>(mask, handle), ...);
  }
};

}  // namespace tact

#endif  // TACT_COMPONENT_DATA_FANOUT_HPP
