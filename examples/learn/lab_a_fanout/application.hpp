#ifndef TACT_EXAMPLES_LEARN_LAB_A_FANOUT_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_LAB_A_FANOUT_APPLICATION_HPP

#include <cstdint>
#include <iostream>
#include <string>
#include "tact/tact.hpp"

namespace learn_lab_a_fanout
{
using Host = tact::Application<>;

using Split = tact::DataFanout<Host, int, "RawFrame", "FrameRouteMask", "PreviewFrame",
                               "RecordFrame">;

struct Preview : tact::Module<Host, tact::Listen<"PreviewFrame">, tact::InPort<int, "PreviewFrame">>
{
  using Module::Module;
  int result = -1;
  int count = 0;
  void run() override
  {
    if (const int * input = get<"PreviewFrame">())
    {
      result = *input;
      ++count;
      std::cout << "preview=" << result << std::endl;
    }
  }
};

struct Recorder : tact::Module<Host, tact::Listen<"RecordFrame">, tact::InPort<int, "RecordFrame">>
{
  using Module::Module;
  int result = -1;
  int count = 0;
  void run() override
  {
    if (const int * input = get<"RecordFrame">())
    {
      result = *input;
      ++count;
      std::cout << "record=" << result << std::endl;
    }
  }
};

struct FrameSource : tact::Module<Host, tact::Timer<150>, tact::OutPort<int, "RawFrame">,
                                  tact::OutPort<tact::FanoutControl, "FrameRouteMask">,
                                  tact::Depends<Split>>
{
  using Module::Module;
  int frame = 0;
  int limit = 8;
  bool record = true;
  void run() override
  {
    if (frame >= limit)
    {
      this->parent().request_stop();
      return;
    }
    ++frame;
    send<"RawFrame">(int{frame});
    const std::uint64_t mask = record ? 3 : 1;
    send<"FrameRouteMask">(tact::FanoutControl{mask});
    getComponent<Split>().run();
  }
};

using Application = tact::Application<Split, Preview, Recorder, FrameSource>;
}  // namespace learn_lab_a_fanout
#endif
