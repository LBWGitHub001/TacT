#ifndef TACT_EXAMPLES_35_ISOLATION_APPLICATION_HPP
#define TACT_EXAMPLES_35_ISOLATION_APPLICATION_HPP

#include <iostream>
#include <string>

#include "tact/tact.hpp"

namespace lesson_35_isolation
{
using Host = tact::Application<>;

/// 产生一个可复现的样本。
struct Camera : tact::Module<Host, tact::Timer<500>, tact::OutPort<int, "RawFrame">>
{
  using Module::Module;
  int frame = 0;
  int divider = 1;
  int ticks = 0;

  void run() override
  {
    if (++ticks % divider != 0) return;
    send<"RawFrame">(frame + 1);
    ++frame;
  }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::Listen<"RawFrame">,
                               tact::InPort<int, "RawFrame">>
{
  using Module::Module;
  int result = -1;
  int limit = 20;
  std::string label = "first=";
  void run() override
  {
    const auto * input = get<"RawFrame">();
    if (!input) return;
    result = *input;
    std::cout << label + std::to_string(result) + "\n" << std::flush;
    if (result >= limit) this->parent().request_stop();
  }
};

/// 用相同 Topic 的两个装配实例验证独立接线和状态。
struct Application : tact::Application<Camera, Receiver>
{
  void configure(int frames, int divider, std::string label)
  {
    getComponent<Camera>().divider = divider;
    auto & receiver = getComponent<Receiver>();
    receiver.limit = frames;
    receiver.label = label;
  }
};

} // namespace lesson_35_isolation

#endif // TACT_EXAMPLES_35_ISOLATION_APPLICATION_HPP
