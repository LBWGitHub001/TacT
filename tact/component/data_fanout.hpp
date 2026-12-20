#ifndef TACT_COMPONENT_DATA_FANOUT_HPP
#define TACT_COMPONENT_DATA_FANOUT_HPP

#include <cstddef>
#include <cstdint>
#include <utility>

#include "tact/component/router.hpp"
#include "tact/port/in_port.hpp"
#include "tact/port/out_port.hpp"

namespace tact
{

/// DataFanout 控制载荷。bit i 对应第 i 个 OutTopic。空槽当作全发。
struct FanoutControl
{
  std::uint64_t mask{~std::uint64_t{0}};
};

/// 端口分发。控制口是语义 Input；原始数据一路 In，按 mask 发到 N 路 Out。
///
/// 不是 Module，不占线程。`run` 由 `spin_once` 或某个 Module 同步调用。
///
/// @tparam Parent 上层（通常是 Application）
/// @tparam Type 数据载荷
/// @tparam InTopic 原始数据 Topic
/// @tparam CtrlTopic 控制线 Topic
/// @tparam OutTopics 出口 Topic
template <
  typename Parent,
  typename Type,
  typename InTopic,
  typename CtrlTopic,
  typename... OutTopics>
class DataFanout : public Router<
                     Parent,
                     InPort<FanoutControl, CtrlTopic>,
                     InPort<Type, InTopic>,
                     OutPort<Type, OutTopics>...>
{
  static_assert(sizeof...(OutTopics) >= 1, "DataFanout 至少一路 Out");
  static_assert(sizeof...(OutTopics) <= 64, "DataFanout 最多 64 路 Out");

  using Base = Router<
    Parent,
    InPort<FanoutControl, CtrlTopic>,
    InPort<Type, InTopic>,
    OutPort<Type, OutTopics>...>;

 public:
  using typename Base::Port;
  using Base::Base;

  void run() final
  {
    DataHandle<Type> h = this->Port::template handle<InTopic>();
    if (!h) {
      return;
    }
    const FanoutControl * c = this->Port::template get<CtrlTopic>();
    const std::uint64_t mask = c != nullptr ? c->mask : ~std::uint64_t{0};
    send_masked(mask, h, std::index_sequence_for<OutTopics...>{});
  }

 private:
  /// 诊断时保留 DataFanout 角色，即使业务类改名也能识别。
  const char * view_role() const override { return "DataFanout"; }

  template <std::size_t I, typename Topic>
  void send_bit(std::uint64_t mask, const DataHandle<Type> & handle)
  {
    if ((mask & (std::uint64_t{1} << I)) != 0) {
      this->Port::template send<Topic>(handle);
    }
  }

  template <std::size_t... I>
  void send_masked(std::uint64_t mask, const DataHandle<Type> & handle, std::index_sequence<I...>)
  {
    (send_bit<I, OutTopics>(mask, handle), ...);
  }
};

}  // namespace tact

#endif  // TACT_COMPONENT_DATA_FANOUT_HPP
