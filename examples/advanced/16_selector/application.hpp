#ifndef TACT_EXAMPLES_16_SELECTOR_APPLICATION_HPP
#define TACT_EXAMPLES_16_SELECTOR_APPLICATION_HPP

#include <cstddef>
#include <iostream>

#include "tact/tact.hpp"

namespace lesson_16_selector
{
using Host = tact::Application<>;

using Select =
    tact::DataSelector<Host, int, "SelectedFrame", "FrameSelection", "MainFrame", "BackupFrame">;
/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::Listen<"SelectedFrame">,
                               tact::InPort<int, "SelectedFrame">>
{
  using Module::Module;
  int result = -1;
  int limit = 10;
  int received = 0;
  int first = 0;
  bool valid = true;
  void run() override
  {
    const auto * input = get<"SelectedFrame">();
    if (!input) return;
    result = *input;
    if (++received % 2 == 1)
    {
      first = result;
    }
    else
    {
      std::cout << "main=" << first << " backup=" << result << std::endl;
      valid &= first == 9 + received / 2 && result == 19 + received / 2;
      if (received >= 2 * limit) this->parent().request_stop();
    }
  }
};

struct ModeSource
    : tact::Module<Host, tact::Timer<500>, tact::OutPort<int, "MainFrame">,
                   tact::OutPort<int, "BackupFrame">,
                   tact::OutPort<tact::SelectorControl, "FrameSelection">>
{
  ModeSource(Host & host, Select & select) : Module(host), select(select) {}

  Select & select;
  int tick = 0;
  void run() override
  {
    const std::size_t index = tick % 2;
    send<"MainFrame">(10 + tick / 2);
    send<"BackupFrame">(20 + tick / 2);
    send<"FrameSelection">(tact::SelectorControl{index});
    select.run();
    ++tick;
  }
};

/// 在主备输入之间切换。
struct Application : Host
{
  Select select{*this};
  Receiver receiver{*this};
  ModeSource driver{*this, select};
};

static_assert(tact::check_application<ModeSource, Select, Receiver>());
} // namespace lesson_16_selector

#endif // TACT_EXAMPLES_16_SELECTOR_APPLICATION_HPP
