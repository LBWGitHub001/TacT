#ifndef TACT_EXAMPLES_29_PAYLOAD_APPLICATION_HPP
#define TACT_EXAMPLES_29_PAYLOAD_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_29_payload
{
using Host = tact::Application<>;

/// 产生一个可复现的样本。
struct Source : tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, tact::Topic<"RawSample">>>
{
  using Module::Module;

  void run() override { this->Port::send<tact::Topic<"RawSample">>(7); }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"RawSample">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"RawSample">>()) {
      result = *input;
    }
  }
};

/// 用编译期检查定位同一 Topic 两端的类型冲突。
struct Application : Host
{
  Source source{*this};
  Receiver receiver{*this};
};

static_assert(tact::check_application<Source, Receiver>());
}  // namespace lesson_29_payload

#endif  // TACT_EXAMPLES_29_PAYLOAD_APPLICATION_HPP
