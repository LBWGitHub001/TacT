#ifndef TACT_EXAMPLES_30_DUPLICATE_APPLICATION_HPP
#define TACT_EXAMPLES_30_DUPLICATE_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_30_duplicate
{
using Host = tact::Application<>;

/// 产生一个可复现的样本。
struct Primary : tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, tact::Topic<"MainFrame">>>
{
  using Module::Module;

  void run() override { this->Port::send<tact::Topic<"MainFrame">>(1); }
};

/// 产生一个可复现的样本。
struct Backup
    : tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, tact::Topic<"BackupFrame">>>
{
  using Module::Module;

  void run() override { this->Port::send<tact::Topic<"BackupFrame">>(2); }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Preview : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"MainFrame">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"MainFrame">>()) {
      result = *input;
    }
  }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Archive
    : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"BackupFrame">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"BackupFrame">>()) {
      result = *input;
    }
  }
};

/// 为两个输出分配独立的语义 Topic。
struct Application : Host
{
  Primary primary{*this};
  Backup backup{*this};
  Preview preview{*this};
  Archive archive{*this};
};

static_assert(tact::check_application<Primary, Backup, Preview, Archive>());
}  // namespace lesson_30_duplicate

#endif  // TACT_EXAMPLES_30_DUPLICATE_APPLICATION_HPP
