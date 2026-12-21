#pragma once

#include <chrono>
#include <thread>
#include "tact/tact.hpp"

namespace lesson_37_delivery
{
using Host = tact::Application<>;

struct Controller : tact::Module<Host, tact::Timer<500>, tact::ResponsePort<int, "Command">>
{
  using Module::Module;
  int limit = 20;
  int confirmed = 0;

  void run() override
  {
    deliver<"Command">(confirmed + 1);
    if (++confirmed == limit) parent().request_stop();
  }
};

struct Motor : tact::Module<Host, tact::Listen<"Command">, tact::RequestPort<int, "Command">>
{
  using Module::Module;
  bool slow = false;
  int last = 0;

  void run() override
  {
    // 只延迟第一条指令，观察发送端在等谁。
    if (slow && last == 0) std::this_thread::sleep_for(std::chrono::milliseconds(120));
    if (const int * command = take<"Command">()) last = *command;
  }
};

struct Application : tact::System<Controller, Motor>
{
  Controller controller{*this};
  Motor motor{*this};
};
}  // namespace lesson_37_delivery
