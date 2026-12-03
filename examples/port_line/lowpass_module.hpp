#ifndef REFACTOR_EXAMPLES_PORT_LINE_LOWPASS_MODULE_HPP
#define REFACTOR_EXAMPLES_PORT_LINE_LOWPASS_MODULE_HPP

#include "framework/module/module.hpp"
#include "topics.hpp"

namespace port_line
{

struct Application;

/// 一阶 IIR 低通。上一拍输出存在成员里，不走 LocalBus。
struct LowPassModule : refactor::Module<
                         Application,
                         refactor::InputTrigger,
                         refactor::InPort<Sample, GenToLpf>,
                         refactor::OutPort<Sample, LpfToConv>>
{
  using Base = refactor::Module<
    Application,
    refactor::InputTrigger,
    refactor::InPort<Sample, GenToLpf>,
    refactor::OutPort<Sample, LpfToConv>>;

  /// @param parent 装配根
  explicit LowPassModule(Application & parent);

  void run() override;

 private:
  float y_ = 0;
  float alpha_ = 0.2f;
};

}  // namespace port_line

#endif  // REFACTOR_EXAMPLES_PORT_LINE_LOWPASS_MODULE_HPP
