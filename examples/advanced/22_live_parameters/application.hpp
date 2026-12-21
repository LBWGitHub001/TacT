#ifndef TACT_EXAMPLES_22_LIVE_PARAMETERS_APPLICATION_HPP
#define TACT_EXAMPLES_22_LIVE_PARAMETERS_APPLICATION_HPP

#include <variant>

#include "tact/tact.hpp"

namespace lesson_22_live_parameters
{
using Host = tact::Application<>;

/// 在第 2 拍发布新增益。只有该模块写参数，避免多个写者覆盖彼此的修改。
struct Update : tact::Module<Host, tact::SelfTrigger>
{
  /// @param parent 装配根
  /// @param parameters 由装配根持有，生命周期覆盖本模块
  Update(Host & parent, tact::Parameter<Host> & parameters)
      : Module(parent), parameters_(parameters)
  {
  }

  void run() override
  {
    if (++tick_ == 2) {
      parameters_.set("gain", 7);
    }
  }

 private:
  tact::Parameter<Host> & parameters_;
  int tick_ = 0;
};

/// 每拍从只读句柄取得当前快照，避免一直使用启动时的旧值。
struct Monitor : tact::Module<Host, tact::SelfTrigger>
{
  using Module::Module;
  tact::GlobalBus<tact::ParamTable, tact::ParamTopic>::ReadOnly table;
  int gain = 0;

  void init() override { CREATE_GLOBAL_BUS(table); }
  void run() override { gain = std::get<int>(table.value().get("gain")); }
};

/// 按声明顺序先加载参数，再更新，最后读取。此顺序依赖串行 spin_once。
struct Application : Host
{
  tact::Parameter<Host> parameters{*this, "gain: 3\n"};
  Update update{*this, parameters};
  Monitor monitor{*this};
};

}  // namespace lesson_22_live_parameters

#endif  // TACT_EXAMPLES_22_LIVE_PARAMETERS_APPLICATION_HPP
