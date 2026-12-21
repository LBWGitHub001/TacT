#ifndef TACT_EXAMPLES_LEARN_06_DEVICE_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_06_DEVICE_APPLICATION_HPP

#include <iostream>
#include <thread>

#include "tact/tact.hpp"

namespace learn_06_device
{
using Host = tact::Application<>;

struct Frame
{
  int id;
};

struct Camera : tact::Device<Host, tact::OutPort<Frame, "RawFrame">>
{
  using Device::Device;
  void replay(int id)
  {
    std::cout << "role=device_callback id=" << id << " thread=" << std::this_thread::get_id()
              << std::endl;
    send<"RawFrame">(Frame{id});
  }
};

struct Detector : tact::Module<Host, tact::Listen<"RawFrame">, tact::InPort<Frame, "RawFrame">>
{
  using Module::Module;
  int last = -1;
  int received = 0;
  int limit = 10;
  void run() override
  {
    const Frame * frame = get<"RawFrame">();
    if (!frame) return;
    last = frame->id;
    ++received;
    std::cout << "role=detector id=" << frame->id << " thread=" << std::this_thread::get_id()
              << std::endl;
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
    std::cout << "role=replay id=" << next << " thread=" << std::this_thread::get_id() << std::endl;
    if (next >= 42 + limit) return;
    getComponent<Camera>().replay(next++);
  }
};

using Application = tact::Application<Camera, Detector, Replay>;

}  // namespace learn_06_device

#endif
