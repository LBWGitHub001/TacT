#ifndef TACT_EXAMPLES_21_PLUGIN_APPLICATION_HPP
#define TACT_EXAMPLES_21_PLUGIN_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_21_plugin
{
using Host = tact::Application<>;

/// 可复用的启动诊断能力，只在初始化线程中修改。
struct Diagnostic
{
  int boots = 0;
};

/// 组合 Initial 层和诊断能力，不分配线程或端口。
struct Probe : tact::Plugin<Host, tact::layer::Initial, Diagnostic>
{
  using Plugin::Plugin;
  void init() override { ++boots; }
};

/// 业务模块持续运行，启动诊断只执行一次。
struct Heartbeat : tact::Module<Host, tact::Timer<1000>>
{
  using Module::Module;
  int ticks = 0;
  int limit = 10;
  void run() override
  {
    std::cout << "ticks=" << ++ticks << std::endl;
    if (ticks == limit) this->parent().request_stop();
  }
};

/// 通过 Plugin 将启动诊断加入组件树。
struct Application : tact::System<Probe, Heartbeat>
{
  Probe probe{*this};
  Heartbeat heartbeat{*this};
};

} // namespace lesson_21_plugin

#endif // TACT_EXAMPLES_21_PLUGIN_APPLICATION_HPP
