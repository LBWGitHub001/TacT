#ifndef TACT_EXAMPLES_13_CONFIGURATION_APPLICATION_HPP
#define TACT_EXAMPLES_13_CONFIGURATION_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_13_configuration
{
using Host = tact::Application<>;

/// 绑定只读参数表，按约定类型读取配置。
struct Camera : tact::Module<Host, tact::Timer<1000>, tact::OutPort<int, "Exposure">>
{
  using Module::Module;
  tact::ParamReader params;
  int value = 0;
  void init() override { initParam(params); }
  void run() override
  {
    value = params.get<int>("camera.exposure");
    send<"Exposure">(int{value});
  }
};

/// 绑定只读参数表，按约定类型读取配置。
struct Tracker : tact::Module<Host, tact::Listen<"Exposure">,
                              tact::InPort<int, "Exposure">>
{
  using Module::Module;
  tact::ParamReader params;
  int value = 0;
  void init() override { initParam(params); }
  int score = 0;
  bool visible = false;
  int limit = 10;
  void run() override
  {
    const auto * event = get<"Exposure">();
    if (!event) return;
    value = params.get<int>("tracker.threshold");
    visible = score >= value;
    std::cout << "exposure=" << *event << " threshold=" << value << " score=" << score
              << " visible=" << visible << std::endl;
    if (++score == limit) this->parent().request_stop();
  }
};

/// 两个模块读取同一张表的不同子键。
using AppBase = tact::Application<tact::Parameter<Host>, Camera, Tracker>;
struct Application : AppBase
{
  Application() : AppBase(tact::componentArgs<tact::Parameter<Host>>(
    "camera:\n  exposure: 8\ntracker:\n  threshold: 4\n")) {}
};

} // namespace lesson_13_configuration

#endif // TACT_EXAMPLES_13_CONFIGURATION_APPLICATION_HPP
