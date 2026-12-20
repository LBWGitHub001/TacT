#ifndef TACT_EXAMPLES_35_ISOLATION_APPLICATION_HPP
#define TACT_EXAMPLES_35_ISOLATION_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_35_isolation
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

/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"RawFrame">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"RawFrame">>()) {
      result = *input;
    }
  }
};

/// 用相同 Topic 的两个装配实例验证独立接线和状态。
struct Application : Host
{
  Camera camera{*this};
  Receiver receiver{*this};
};

static_assert(tact::check_application<Camera, Receiver>());
}  // namespace lesson_35_isolation

#endif  // TACT_EXAMPLES_35_ISOLATION_APPLICATION_HPP
