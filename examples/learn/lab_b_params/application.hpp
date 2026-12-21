#ifndef TACT_EXAMPLES_LEARN_LAB_B_PARAMS_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_LAB_B_PARAMS_APPLICATION_HPP

#include <iostream>
#include <stdexcept>
#include <string>
#include "tact/tact.hpp"

namespace learn_lab_b_params
{
using Host = tact::Application<>;

struct Gain : tact::Module<Host, tact::Timer<150>, tact::Depends<tact::Parameter<Host>>>
{
  using Module::Module;
  tact::ParamReader params;
  int sample = 0;
  int limit = 6;
  int value = 0;
  int before = 0;
  int after = 0;
  bool live = true;
  void init() override { initParam(params); }
  void run() override
  {
    value = params.get<int>("gain");
    if (sample == 0) before = value;
    if (live && sample == 2)
    {
      getComponent<tact::Parameter<Host>>().set("gain", 7);
    }
    after = params.get<int>("gain");
    std::cout << "gain=" << after << " sample=" << sample << std::endl;
    if (++sample >= limit) this->parent().request_stop();
  }
};

struct Application : tact::Application<tact::Parameter<Host>, Gain>
{
  Application() : Application(std::string{"gain: 3\n"}) {}
  explicit Application(std::string yaml)
      : tact::Application<tact::Parameter<Host>, Gain>(
            tact::componentArgs<tact::Parameter<Host>>(std::move(yaml)))
  {
  }
};
}  // namespace learn_lab_b_params
#endif
