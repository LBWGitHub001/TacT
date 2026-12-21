#ifndef TACT_EXAMPLES_02_PORTS_APPLICATION_HPP
#define TACT_EXAMPLES_02_PORTS_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_02_ports
{
using Host = tact::Application<>;

/// 从 7 开始逐拍递增。
struct Source : tact::Module<Host, tact::Timer<1000>, tact::OutPort<int, "RawSample">>
{
  using Module::Module;

  int sample = 7;
  void run() override { send<"RawSample">(sample++); }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::Listen<"RawSample">,
                               tact::InPort<int, "RawSample">>
{
  using Module::Module;
  int result = -1;
  int limit = 10;
  void run() override
  {
    const auto * input = get<"RawSample">();
    if (!input) return;
    result = *input;
    std::cout << "sample=" << result << std::endl;
    if (result >= 6 + limit) this->parent().request_stop();
  }
};

/// 用同一载荷和 Topic 配对两个端口。
struct Application : Host
{
  Source source{*this};
  Receiver receiver{*this};
};

static_assert(tact::check_application<Source, Receiver>());
} // namespace lesson_02_ports

#endif // TACT_EXAMPLES_02_PORTS_APPLICATION_HPP
