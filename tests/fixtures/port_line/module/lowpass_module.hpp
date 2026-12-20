#ifndef REFACTOR_EXAMPLES_PORT_LINE_LOWPASS_MODULE_HPP
#define REFACTOR_EXAMPLES_PORT_LINE_LOWPASS_MODULE_HPP

#include "tact/tact.hpp"
#include "types.hpp"

namespace port_line
{

struct Application;

/// 一阶 IIR 低通。上一拍输出存在成员里，不走 LocalBus。
struct LowPassModule : tact::Module<Application, tact::InputTrigger<tact::Topic<"SineSample">>,
                                    tact::InPort<Sample, tact::Topic<"SineSample">>,
                                    tact::OutPort<Sample, tact::Topic<"LowPassSample">>>
{
  using Base = tact::Module<Application, tact::InputTrigger<tact::Topic<"SineSample">>,
                            tact::InPort<Sample, tact::Topic<"SineSample">>,
                            tact::OutPort<Sample, tact::Topic<"LowPassSample">>>;

  /// @param parent 装配根
  explicit LowPassModule(Application & parent);

  void run() override;

 private:
  float y_ = 0;
  float alpha_ = 0.2f;
};

}  // namespace port_line

#endif  // REFACTOR_EXAMPLES_PORT_LINE_LOWPASS_MODULE_HPP
