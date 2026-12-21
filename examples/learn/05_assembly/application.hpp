#ifndef TACT_EXAMPLES_LEARN_05_ASSEMBLY_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_05_ASSEMBLY_APPLICATION_HPP

#include <atomic>
#include <iostream>

#include "tact/tact.hpp"

namespace learn_05_assembly
{
using Host = tact::Application<>;
inline std::atomic<int> g_init_order{0};

struct Source : tact::Module<Host, tact::Timer<200>, tact::OutPort<int, "RawSample">>
{
  using Module::Module;
  int sample = 7;
  int limit = 10;
  int sent = 0;
  int init_order = 0;
  void init() override
  {
    init_order = ++g_init_order;
    std::cout << "init Source order=" << init_order << std::endl;
  }
  void run() override
  {
    if (sent >= limit) return;
    send<"RawSample">(sample++);
    ++sent;
  }
};

struct Mid : tact::Module<Host, tact::Listen<"RawSample">, tact::InPort<int, "RawSample">,
                          tact::OutPort<int, "CalibratedSample">, tact::Depends<Source>>
{
  using Module::Module;
  int init_order = 0;
  void init() override
  {
    init_order = ++g_init_order;
    (void)getComponent<Source>().sample;
    std::cout << "init Mid order=" << init_order << std::endl;
  }
  void run() override
  {
    if (const int * sample = get<"RawSample">()) send<"CalibratedSample">(*sample - 2);
  }
};

struct Sink : tact::Module<Host, tact::Listen<"CalibratedSample">,
                           tact::InPort<int, "CalibratedSample">>
{
  using Module::Module;
  int result = -1;
  int received = 0;
  int limit = 10;
  int init_order = 0;
  void init() override
  {
    init_order = ++g_init_order;
    std::cout << "init Sink order=" << init_order << std::endl;
  }
  void run() override
  {
    if (const int * input = get<"CalibratedSample">())
    {
      result = *input;
      ++received;
      std::cout << "calibrated=" << result << std::endl;
      if (received >= limit) this->parent().request_stop();
    }
  }
};

/// 反向声明三级管线。Depends 与端口上游仍先构造 Source。
using PipelineApp = tact::Application<Sink, Mid, Source>;
using Application = PipelineApp;

struct Ping : tact::Module<Host, tact::Timer<200>, tact::OutPort<int, "Ping">, tact::InPort<int, "Pong">>
{
  using Module::Module;
  int ticks = 0;
  int limit = 10;
  void run() override
  {
    send<"Ping">(++ticks);
    if (ticks >= limit) this->parent().request_stop();
  }
};

struct Pong : tact::Module<Host, tact::Listen<"Ping">, tact::InPort<int, "Ping">,
                           tact::OutPort<int, "Pong">>
{
  using Module::Module;
  int last = 0;
  void run() override
  {
    if (const int * ping = get<"Ping">())
    {
      last = *ping;
      send<"Pong">(last);
      std::cout << "feedback=" << last << std::endl;
    }
  }
};

/// 数据反馈环合法；Depends 循环才会被拒绝。
using FeedbackApp = tact::Application<Ping, Pong>;

}  // namespace learn_05_assembly

#endif
