#ifndef TACT_EXAMPLES_LEARN_11_TIMEOUT_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_11_TIMEOUT_APPLICATION_HPP

#include <chrono>
#include <iostream>
#include <thread>

#include "tact/tact.hpp"

namespace learn_11_timeout
{
using Host = tact::Application<>;

struct Camera : tact::Module<Host, tact::Timer<80>, tact::OutPort<int, "Frame">>
{
  using Module::Module;
  int sequence = 0;
  void run() override { send<"Frame">(++sequence); }
};

struct Detector : tact::Module<Host, tact::Listen<"Frame">, tact::InPort<int, "Frame">>
{
  using Module::Module;
  bool slow = false;
  int limit = 8;
  int processed = 0;
  void run() override
  {
    if (!get<"Frame">()) return;
    if (slow) std::this_thread::sleep_for(std::chrono::milliseconds(80));
    if (++processed >= limit) parent().request_stop();
  }
};

using RunApp = tact::Application<Camera, Detector>;

struct Controller : tact::Module<Host, tact::Timer<80>, tact::ResponsePort<int, "Command">>
{
  using Module::Module;
  int confirmed = 0;
  int limit = 8;
  void run() override
  {
    deliver<"Command">(confirmed + 1);
    if (++confirmed >= limit) parent().request_stop();
  }
};

struct Motor : tact::Module<Host, tact::Listen<"Command">, tact::RequestPort<int, "Command">>
{
  using Module::Module;
  bool slow = false;
  int last = 0;
  void run() override
  {
    if (slow && last == 0) std::this_thread::sleep_for(std::chrono::milliseconds(120));
    if (const int * command = take<"Command">()) last = *command;
  }
};

using DeliveryApp = tact::Application<Controller, Motor>;
using Application = RunApp;

}  // namespace learn_11_timeout

#endif
