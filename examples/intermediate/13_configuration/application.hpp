#ifndef TACT_EXAMPLES_13_CONFIGURATION_APPLICATION_HPP
#define TACT_EXAMPLES_13_CONFIGURATION_APPLICATION_HPP

#include <variant>

#include "tact/tact.hpp"

namespace lesson_13_configuration
{
using Host = tact::Application<>;

using Parameters = tact::GlobalBus<tact::ParamTable, tact::ParamTopic>::ReadOnly;
/// 绑定只读参数表，按约定类型读取配置。
struct Camera : tact::Module<Host, tact::SelfTrigger>
{
  using Module::Module;
  Parameters table;
  int value = 0;
  void init() override { CREATE_GLOBAL_BUS(table); }
  void run() override { value = std::get<int>(table.value().get("camera.exposure")); }
};

/// 绑定只读参数表，按约定类型读取配置。
struct Tracker : tact::Module<Host, tact::SelfTrigger>
{
  using Module::Module;
  Parameters table;
  int value = 0;
  void init() override { CREATE_GLOBAL_BUS(table); }
  void run() override { value = std::get<int>(table.value().get("tracker.threshold")); }
};

/// 两个模块读取同一张表的不同子键。
struct Application : Host
{
  tact::Parameter<Host> parameters{*this, "camera:\n  exposure: 8\ntracker:\n  threshold: 4\n"};
  Camera camera{*this};
  Tracker tracker{*this};
};

}  // namespace lesson_13_configuration

#endif  // TACT_EXAMPLES_13_CONFIGURATION_APPLICATION_HPP
