#ifndef TACT_EXAMPLES_LEARN_S1_TWO_MODULES_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_S1_TWO_MODULES_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace learn_s1_two_modules
{
using Host = tact::Application<>;

struct Source : tact::Module<Host, tact::Timer<200>, tact::OutPort<int, "RawSample">>
{
  using Module::Module;
  int sample = 7;
  void run() override { send<"RawSample">(sample++); }
};

struct Receiver : tact::Module<Host, tact::Listen<"RawSample">, tact::InPort<int, "RawSample">>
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

using Application = tact::Application<Receiver, Source>;
}  // namespace learn_s1_two_modules
#endif
