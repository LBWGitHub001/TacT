#ifndef TACT_EXAMPLES_05_PIPELINE_APPLICATION_HPP
#define TACT_EXAMPLES_05_PIPELINE_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_05_pipeline
{
using Host = tact::Application<>;

/// 从 7 开始逐拍递增。
struct Source : tact::Module<Host, tact::Timer<1000>, tact::OutPort<int, "RawSample">>
{
  using Module::Module;

  int sample = 7;
  void run() override { send<"RawSample">(sample++); }
};

/// 把原始读数换算成校准读数。
struct Calibrator : tact::Module<Host, tact::Listen<"RawSample">,
                                 tact::InPort<int, "RawSample">,
                                 tact::OutPort<int, "CalibratedSample">>
{
  using Module::Module;
  void run() override
  {
    if (const int * sample = get<"RawSample">())
    {
      send<"CalibratedSample">(*sample - 2);
    }
  }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::Listen<"CalibratedSample">,
                               tact::InPort<int, "CalibratedSample">>
{
  using Module::Module;
  int result = -1;
  int limit = 10;
  void run() override
  {
    const auto * input = get<"CalibratedSample">();
    if (!input) return;
    result = *input;
    std::cout << "calibrated=" << result << std::endl;
    if (result >= 4 + limit) this->parent().request_stop();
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
} // namespace lesson_05_pipeline

#endif // TACT_EXAMPLES_05_PIPELINE_APPLICATION_HPP
