#ifndef TACT_EXAMPLES_12_PARAMETER_APPLICATION_HPP
#define TACT_EXAMPLES_12_PARAMETER_APPLICATION_HPP

#include <variant>

#include "tact/tact.hpp"

namespace lesson_12_parameter
{
using Host = tact::Application<>;

using Parameters = tact::GlobalBus<tact::ParamTable, tact::ParamTopic>::ReadOnly;
/// 绑定只读参数表，按约定类型读取配置。
struct Gain : tact::Module<Host, tact::SelfTrigger>
{
  using Module::Module;
  Parameters table;
  int value = 0;
  void init() override { CREATE_GLOBAL_BUS(table); }
  void run() override { value = std::get<int>(table.value().get("gain")); }
};

/// 从内嵌配置取出整数增益。
struct Application : Host
{
  tact::Parameter<Host> parameters{*this, "gain: 3\n"};
  Gain gain{*this};
};

}  // namespace lesson_12_parameter

#endif  // TACT_EXAMPLES_12_PARAMETER_APPLICATION_HPP
