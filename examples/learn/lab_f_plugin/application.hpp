#ifndef TACT_EXAMPLES_LEARN_LAB_F_PLUGIN_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_LAB_F_PLUGIN_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace learn_lab_f_plugin
{
using Host = tact::Application<>;

struct Diagnostic
{
  int boots = 0;
};

struct Probe : tact::Plugin<Host, tact::layer::Initial, Diagnostic>
{
  using Plugin::Plugin;
  void init() override { ++boots; }
};

struct Heartbeat : tact::Module<Host, tact::Timer<150>>
{
  using Module::Module;
  int ticks = 0;
  int limit = 6;
  void run() override
  {
    std::cout << "ticks=" << ++ticks << std::endl;
    if (ticks == limit) this->parent().request_stop();
  }
};

using Application = tact::Application<Probe, Heartbeat>;
}  // namespace learn_lab_f_plugin
#endif
