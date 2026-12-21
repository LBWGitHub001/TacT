#ifndef TACT_EXAMPLES_LEARN_S2_CAPTURE_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_S2_CAPTURE_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace learn_s2_capture
{
using Host = tact::Application<>;

struct Camera : tact::Device<Host, tact::OutPort<int, "RawFrame">>
{
  using Device::Device;
  void replay(int frame) { send<"RawFrame">(int{frame}); }
};

struct Detector : tact::Module<Host, tact::Listen<"RawFrame">, tact::InPort<int, "RawFrame">>
{
  using Module::Module;
  int last = -1;
  int received = 0;
  int limit = 10;
  void run() override
  {
    const int * frame = get<"RawFrame">();
    if (!frame) return;
    last = *frame;
    ++received;
    std::cout << "frame=" << last << std::endl;
    if (received >= limit) this->parent().request_stop();
  }
};

struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera>>
{
  using Module::Module;
  int next = 42;
  int limit = 10;
  void run() override
  {
    if (next >= 42 + limit) return;
    getComponent<Camera>().replay(next++);
  }
};

using Application = tact::Application<Camera, Detector, Replay>;
}  // namespace learn_s2_capture
#endif
