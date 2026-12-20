#ifndef TACT_EXAMPLES_16_SELECTOR_APPLICATION_HPP
#define TACT_EXAMPLES_16_SELECTOR_APPLICATION_HPP

#include <cstddef>

#include "tact/tact.hpp"

namespace lesson_16_selector
{
using Host = tact::Application<>;

/// 产生一个可复现的样本。
struct Primary : tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, tact::Topic<"MainFrame">>>
{
  using Module::Module;

  void run() override { this->Port::send<tact::Topic<"MainFrame">>(10); }
};

/// 产生一个可复现的样本。
struct Backup
    : tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, tact::Topic<"BackupFrame">>>
{
  using Module::Module;

  void run() override { this->Port::send<tact::Topic<"BackupFrame">>(20); }
};

/// 按输入声明顺序选择一路，从 0 开始编号。
struct Switch : tact::Module<Host, tact::SelfTrigger,
                             tact::OutPort<tact::SelectorControl, tact::Topic<"FrameSelection">>>
{
  using Module::Module;
  std::size_t index = 0;
  void run() override
  {
    this->Port::send<tact::Topic<"FrameSelection">>(tact::SelectorControl{index});
  }
};
using Select =
    tact::DataSelector<Host, int, tact::Topic<"SelectedFrame">, tact::Topic<"FrameSelection">,
                       tact::Topic<"MainFrame">, tact::Topic<"BackupFrame">>;
/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver
    : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"SelectedFrame">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"SelectedFrame">>()) {
      result = *input;
    }
  }
};

/// 在主备输入之间切换。
struct Application : Host
{
  Primary primary{*this};
  Backup backup{*this};
  Switch control{*this};
  Select select{*this};
  Receiver receiver{*this};
};

static_assert(tact::check_application<Primary, Backup, Switch, Select, Receiver>());
}  // namespace lesson_16_selector

#endif  // TACT_EXAMPLES_16_SELECTOR_APPLICATION_HPP
