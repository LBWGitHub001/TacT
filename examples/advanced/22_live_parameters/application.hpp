#ifndef TACT_EXAMPLES_22_LIVE_PARAMETERS_APPLICATION_HPP
#define TACT_EXAMPLES_22_LIVE_PARAMETERS_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_22_live_parameters
{
using Host = tact::Application<>;

/// 偶数拍发布递增的增益，奇数拍恢复基准值 3。只有该模块写参数，避免多个写者覆盖彼此的修改。
struct Update : tact::Module<Host, tact::Timer<500>, tact::OutPort<int, "GainVersion">>
{
  /// @param parent 装配根
  /// @param parameters 由装配根持有，生命周期覆盖本模块
  Update(Host & parent, tact::Parameter<Host> & parameters)
      : Module(parent), parameters_(parameters)
  {
  }

  void run() override
  {
    if (++tick_ > 1)
    {
      parameters_.set("gain", tick_ % 2 == 0 ? 6 + tick_ / 2 : 3);
    }
    send<"GainVersion">(int{tick_});
  }

 private:
  tact::Parameter<Host> & parameters_;
  int tick_ = 0;
};

/// 每拍从只读句柄取得当前快照，避免一直使用启动时的旧值。
struct Monitor : tact::Module<Host, tact::Listen<"GainVersion">,
                              tact::InPort<int, "GainVersion">>
{
  using Module::Module;
  tact::ParamReader params;
  int gain = 0;
  int limit = 10;
  int before = 0;
  bool valid = true;
  void init() override { initParam(params); }
  void run() override
  {
    const auto * event = get<"GainVersion">();
    if (!event) return;
    gain = params.get<int>("gain");
    if (*event % 2 == 1)
    {
      before = gain;
    }
    else
    {
      std::cout << "before=" << before << " after=" << gain << std::endl;
      valid &= before == 3 && gain == 6 + *event / 2;
      if (*event >= limit * 2) this->parent().request_stop();
    }
  }
};

/// 参数快照发布后再发送版本号，唤醒读者。
struct Application : tact::System<tact::Parameter<Host>, Update, Monitor>
{
  tact::Parameter<Host> parameters{*this, "gain: 3\n"};
  Update update{*this, parameters};
  Monitor monitor{*this};
};

} // namespace lesson_22_live_parameters

#endif // TACT_EXAMPLES_22_LIVE_PARAMETERS_APPLICATION_HPP
