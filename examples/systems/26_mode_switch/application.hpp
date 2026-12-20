#ifndef TACT_EXAMPLES_26_MODE_SWITCH_APPLICATION_HPP
#define TACT_EXAMPLES_26_MODE_SWITCH_APPLICATION_HPP

#include <cstddef>
#include <cstdint>

#include "tact/tact.hpp"

namespace lesson_26_mode_switch
{
using Host = tact::Application<>;

/// 产生一个可复现的样本。
struct Camera : tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, tact::Topic<"RawFrame">>>
{
  using Module::Module;
  int frame = 0;

  void run() override
  {
    this->Port::send<tact::Topic<"RawFrame">>(frame + 1);
    ++frame;
  }
};

/// 最低位控制自瞄，次低位控制能量机关。
struct Policy : tact::Module<Host, tact::SelfTrigger,
                             tact::OutPort<tact::FanoutControl, tact::Topic<"FrameRouteMask">>>
{
  using Module::Module;
  std::uint64_t mask = 1;
  void run() override
  {
    this->Port::send<tact::Topic<"FrameRouteMask">>(tact::FanoutControl{mask});
  }
};
using Split = tact::DataFanout<Host, int, tact::Topic<"RawFrame">, tact::Topic<"FrameRouteMask">,
                               tact::Topic<"AimFrame">, tact::Topic<"BuffFrame">>;
/// 处理当前模式的图像，将帧号映射为可辨认的模拟指令。
struct Aim : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"AimFrame">>,
                          tact::OutPort<int, tact::Topic<"AimCommand">>>
{
  using Module::Module;

  void run() override
  {
    if (const int * frame = this->Port::get<tact::Topic<"AimFrame">>()) {
      this->Port::send<tact::Topic<"AimCommand">>(*frame * 10);
    }
  }
};

/// 处理当前模式的图像，将帧号映射为可辨认的模拟指令。
struct Buff : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"BuffFrame">>,
                           tact::OutPort<int, tact::Topic<"BuffCommand">>>
{
  using Module::Module;

  void run() override
  {
    if (const int * frame = this->Port::get<tact::Topic<"BuffFrame">>()) {
      this->Port::send<tact::Topic<"BuffCommand">>(*frame * 100);
    }
  }
};

/// 按输入声明顺序选择一路，从 0 开始编号。
struct Switch : tact::Module<Host, tact::SelfTrigger,
                             tact::OutPort<tact::SelectorControl, tact::Topic<"CommandSelection">>>
{
  using Module::Module;
  std::size_t index = 0;
  void run() override
  {
    this->Port::send<tact::Topic<"CommandSelection">>(tact::SelectorControl{index});
  }
};
using Select =
    tact::DataSelector<Host, int, tact::Topic<"SelectedCommand">, tact::Topic<"CommandSelection">,
                       tact::Topic<"AimCommand">, tact::Topic<"BuffCommand">>;
/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver
    : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"SelectedCommand">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"SelectedCommand">>()) {
      result = *input;
    }
  }
};

/// 同步切换帧分发掩码与指令选择索引。
struct Application : Host
{
  Camera camera{*this};
  Policy policy{*this};
  Switch control{*this};
  Split split{*this};
  Aim aim{*this};
  Buff buff{*this};
  Select select{*this};
  Receiver receiver{*this};
};

static_assert(
    tact::check_application<Camera, Policy, Switch, Split, Aim, Buff, Select, Receiver>());
}  // namespace lesson_26_mode_switch

#endif  // TACT_EXAMPLES_26_MODE_SWITCH_APPLICATION_HPP
