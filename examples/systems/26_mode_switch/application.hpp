#ifndef TACT_EXAMPLES_26_MODE_SWITCH_APPLICATION_HPP
#define TACT_EXAMPLES_26_MODE_SWITCH_APPLICATION_HPP

#include <cstddef>
#include <cstdint>
#include <iostream>

#include "tact/tact.hpp"

namespace lesson_26_mode_switch
{
using Host = tact::Application<>;

using Split = tact::DataFanout<Host, int, "RawFrame", "FrameRouteMask", "AimFrame", "BuffFrame">;
/// 处理当前模式的图像，将帧号映射为可辨认的模拟指令。
struct Aim : tact::Router<Host, tact::InPort<int, "AimFrame">,
                          tact::OutPort<int, "AimCommand">>
{
  using Router::Router;

  void run() override
  {
    if (const int * frame = get<"AimFrame">())
    {
      send<"AimCommand">(*frame * 10);
    }
  }
};

/// 处理当前模式的图像，将帧号映射为可辨认的模拟指令。
struct Buff : tact::Router<Host, tact::InPort<int, "BuffFrame">,
                           tact::OutPort<int, "BuffCommand">>
{
  using Router::Router;

  void run() override
  {
    if (const int * frame = get<"BuffFrame">())
    {
      send<"BuffCommand">(*frame * 100);
    }
  }
};

using Select =
    tact::DataSelector<Host, int, "SelectedCommand", "CommandSelection", "AimCommand",
                       "BuffCommand">;
/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::Listen<"SelectedCommand">,
                               tact::InPort<int, "SelectedCommand">>
{
  using Module::Module;
  int result = -1;
  int limit = 10;
  int received = 0;
  int first = 0;
  bool valid = true;
  void run() override
  {
    const auto * input = get<"SelectedCommand">();
    if (!input) return;
    result = *input;
    if (++received % 2 == 1)
    {
      first = result;
    }
    else
    {
      std::cout << "aim=" << first << " buff=" << result << std::endl;
      valid &= first == (received - 1) * 10 && result == received * 100;
      if (received >= 2 * limit) this->parent().request_stop();
    }
  }
};

struct ModeSource
    : tact::Module<Host, tact::Timer<500>, tact::OutPort<int, "RawFrame">,
                   tact::OutPort<tact::FanoutControl, "FrameRouteMask">,
                   tact::OutPort<tact::SelectorControl, "CommandSelection">>
{
  ModeSource(Host & host, Split & split, Aim & aim, Buff & buff, Select & select)
      : Module(host), split(split), aim(aim), buff(buff), select(select)
  {
  }

  Split & split;
  Aim & aim;
  Buff & buff;
  Select & select;
  int tick = 0;
  void run() override
  {
    const std::size_t index = tick % 2;
    send<"RawFrame">(tick + 1);
    send<"FrameRouteMask">(tact::FanoutControl{1u << index});
    split.run();
    if (index == 0)
      aim.run();
    else
      buff.run();
    send<"CommandSelection">(tact::SelectorControl{index});
    select.run();
    ++tick;
  }
};

/// 同步切换帧分发掩码与指令选择索引。
struct Application : Host
{
  Split split{*this};
  Aim aim{*this};
  Buff buff{*this};
  Select select{*this};
  Receiver receiver{*this};
  ModeSource driver{*this, split, aim, buff, select};
};

static_assert(tact::check_application<ModeSource, Split, Aim, Buff, Select, Receiver>());
} // namespace lesson_26_mode_switch

#endif // TACT_EXAMPLES_26_MODE_SWITCH_APPLICATION_HPP
