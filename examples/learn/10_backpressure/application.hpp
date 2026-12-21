#ifndef TACT_EXAMPLES_LEARN_10_BACKPRESSURE_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_10_BACKPRESSURE_APPLICATION_HPP

#include <chrono>
#include <iostream>
#include <thread>

#include "tact/tact.hpp"

namespace learn_10_backpressure
{
using Host = tact::Application<>;

struct PreviewCamera : tact::Module<Host, tact::Timer<50>, tact::OutPort<int, "PreviewFrame">>
{
  using Module::Module;
  int frame = 0;
  int limit = 20;
  void run() override
  {
    send<"PreviewFrame">(++frame);
    if (frame >= limit) this->parent().request_stop();
  }
};

struct PreviewSink : tact::Module<Host, tact::Timer<200>, tact::InPort<int, "PreviewFrame">>
{
  using Module::Module;
  int last = 0;
  int reads = 0;
  int skipped = 0;
  void run() override
  {
    const int * input = get<"PreviewFrame">();
    if (!input) return;
    skipped += last == 0 ? 0 : *input - last - 1;
    last = *input;
    ++reads;
    std::cout << "preview latest=" << last << " skipped=" << skipped << std::endl;
  }
};

using PreviewApp = tact::Application<PreviewCamera, PreviewSink>;

struct Controller : tact::Module<Host, tact::Timer<80>, tact::ResponsePort<int, "Command">>
{
  using Module::Module;
  int confirmed = 0;
  int limit = 8;
  void run() override
  {
    deliver<"Command">(confirmed + 1);
    ++confirmed;
    std::cout << "confirmed=" << confirmed << std::endl;
    if (confirmed >= limit) this->parent().request_stop();
  }
};

struct Motor : tact::Module<Host, tact::Listen<"Command">, tact::RequestPort<int, "Command">>
{
  using Module::Module;
  int last = 0;
  bool slow = false;
  void run() override
  {
    if (slow && last == 0) std::this_thread::sleep_for(std::chrono::milliseconds(30));
    if (const int * command = take<"Command">()) last = *command;
  }
};

using CommandApp = tact::Application<Controller, Motor>;
using Application = PreviewApp;

}  // namespace learn_10_backpressure

#endif
