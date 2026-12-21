#ifndef TACT_EXAMPLES_12_PARAMETER_APPLICATION_HPP
#define TACT_EXAMPLES_12_PARAMETER_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_12_parameter
{
using Host = tact::Application<>;

/// 绑定只读参数表，按约定类型读取配置。
struct Gain : tact::Module<Host, tact::Timer<1000>>
{
  using Module::Module;
  tact::ParamReader params;
  int sample = 0;
  int scaled = 0;
  int value = 0;
  void init() override { initParam(params); }
  int limit = 10;
  void run() override
  {
    value = params.get<int>("gain");
    scaled = ++sample * value;
    std::cout << "gain=" << value << " scaled=" << scaled << std::endl;
    if (sample == limit) this->parent().request_stop();
  }
};

/// 从内嵌配置取出整数增益。
using AppBase = tact::Application<tact::Parameter<Host>, Gain>;
struct Application : AppBase
{
  Application() : AppBase(tact::componentArgs<tact::Parameter<Host>>(
    "gain: 3\n")) {}
};

} // namespace lesson_12_parameter

#endif // TACT_EXAMPLES_12_PARAMETER_APPLICATION_HPP
