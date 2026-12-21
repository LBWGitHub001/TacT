#ifndef TACT_EXAMPLES_31_SLOW_CONSUMER_APPLICATION_HPP
#define TACT_EXAMPLES_31_SLOW_CONSUMER_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_31_slow_consumer
{
using Host = tact::Application<>;

/// 产生一个可复现的样本。
struct Camera : tact::Module<Host, tact::Timer<180>, tact::OutPort<int, "RawFrame">>
{
  using Module::Module;
  int frame = 0;

  void run() override
  {
    send<"RawFrame">(frame + 1);
    ++frame;
  }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::Timer<1000>, tact::InPort<int, "RawFrame">>
{
  using Module::Module;
  int result = -1;
  int limit = 10;
  int reads = 0;
  int previous = 0;
  void run() override
  {
    const auto * input = get<"RawFrame">();
    if (!input)
    {
      this->parent().request_stop();
      return;
    }
    result = *input;
    const int skipped = previous == 0 ? 0 : result - previous - 1;
    std::cout << "latest=" << result << " skipped=" << skipped << std::endl;
    previous = result;
    if (++reads == limit) this->parent().request_stop();
  }
};

/// 采集周期比读取周期短，消费者只看最新帧。
struct Application : tact::System<Camera, Receiver>
{
  Camera camera{*this};
  Receiver receiver{*this};
};

} // namespace lesson_31_slow_consumer

#endif // TACT_EXAMPLES_31_SLOW_CONSUMER_APPLICATION_HPP
