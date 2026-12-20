#ifndef TACT_EXAMPLES_05_PIPELINE_APPLICATION_HPP
#define TACT_EXAMPLES_05_PIPELINE_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_05_pipeline
{
using Host = tact::Application<>;

/// 产生一个可复现的样本。
struct Source : tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, tact::Topic<"RawSample">>>
{
  using Module::Module;

  void run() override { this->Port::send<tact::Topic<"RawSample">>(7); }
};

/// 把原始读数换算成校准读数。
struct Calibrator
    : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"RawSample">>,
                   tact::OutPort<int, tact::Topic<"CalibratedSample">>>
{
  using Module::Module;
  using Raw = tact::Topic<"RawSample">;
  using Calibrated = tact::Topic<"CalibratedSample">;
  void run() override
  {
    if (const int * sample = this->Port::get<Raw>()) {
      this->Port::send<Calibrated>(*sample - 2);
    }
  }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver
    : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"CalibratedSample">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"CalibratedSample">>()) {
      result = *input;
    }
  }
};

/// 沿两条 Wire 逐级校准样本。
struct Application : Host
{
  Source source{*this};
  Calibrator calibrator{*this};
  Receiver receiver{*this};
};

static_assert(tact::check_application<Source, Calibrator, Receiver>());
}  // namespace lesson_05_pipeline

#endif  // TACT_EXAMPLES_05_PIPELINE_APPLICATION_HPP
