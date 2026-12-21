#ifndef TACT_EXAMPLES_LEARN_LAB_E_SIGNAL_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_LAB_E_SIGNAL_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace learn_lab_e_signal
{
using Host = tact::Application<>;

struct PairTrigger : tact::Signal
{
  int pulses = 0;
  void pulse()
  {
    if (++pulses % 2 == 0) notify();
  }
};

struct Capture : tact::Module<Host, PairTrigger>
{
  using Module::Module;
  int limit = 10;
  int frames = 0;
  void run() override
  {
    ++frames;
    std::cout << "captures=" << frames << std::endl;
    if (frames == limit) this->parent().request_stop();
  }
};

struct PulseSource : tact::Module<Host, tact::Timer<80>, tact::Depends<Capture>>
{
  using Module::Module;
  void run() override { getComponent<Capture>().pulse(); }
};

using Application = tact::Application<Capture, PulseSource>;
}  // namespace learn_lab_e_signal
#endif
