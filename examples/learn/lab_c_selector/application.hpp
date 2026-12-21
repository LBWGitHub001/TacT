#ifndef TACT_EXAMPLES_LEARN_LAB_C_SELECTOR_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_LAB_C_SELECTOR_APPLICATION_HPP

#include <cstddef>
#include <iostream>
#include "tact/tact.hpp"

namespace learn_lab_c_selector
{
using Host = tact::Application<>;

using Select =
    tact::DataSelector<Host, int, "SelectedFrame", "FrameSelection", "MainFrame", "BackupFrame">;

struct Receiver : tact::Module<Host, tact::Listen<"SelectedFrame">, tact::InPort<int, "SelectedFrame">>
{
  using Module::Module;
  int result = -1;
  int received = 0;
  int first = 0;
  bool valid = true;
  int limit = 6;
  void run() override
  {
    const auto * input = get<"SelectedFrame">();
    if (!input) return;
    result = *input;
    if (++received % 2 == 1) first = result;
    else
    {
      std::cout << "main=" << first << " backup=" << result << std::endl;
      valid &= first == 9 + received / 2 && result == 19 + received / 2;
      if (received >= 2 * limit) this->parent().request_stop();
    }
  }
};

struct ModeSource : tact::Module<Host, tact::Timer<150>, tact::OutPort<int, "MainFrame">,
                                 tact::OutPort<int, "BackupFrame">,
                                 tact::OutPort<tact::SelectorControl, "FrameSelection">,
                                 tact::Depends<Select>>
{
  using Module::Module;
  int tick = 0;
  void run() override
  {
    const std::size_t index = tick % 2;
    send<"MainFrame">(10 + tick / 2);
    send<"BackupFrame">(20 + tick / 2);
    send<"FrameSelection">(tact::SelectorControl{index});
    getComponent<Select>().run();
    ++tick;
  }
};

using Application = tact::Application<Select, Receiver, ModeSource>;
}  // namespace learn_lab_c_selector
#endif
