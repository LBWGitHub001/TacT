#ifndef TACT_EXAMPLES_21_PLUGIN_APPLICATION_HPP
#define TACT_EXAMPLES_21_PLUGIN_APPLICATION_HPP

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

/// 通过 Plugin 将启动诊断加入组件树。
struct Application : Host
{
  Probe probe{*this};
};

}  // namespace lesson_21_plugin

#endif  // TACT_EXAMPLES_21_PLUGIN_APPLICATION_HPP
