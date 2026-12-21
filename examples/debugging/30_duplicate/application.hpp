#ifndef TACT_EXAMPLES_30_DUPLICATE_APPLICATION_HPP
#define TACT_EXAMPLES_30_DUPLICATE_APPLICATION_HPP

#include <atomic>
#include <iostream>
#include <string>

#include "tact/tact.hpp"

namespace lesson_30_duplicate
{
struct Host : tact::Application<>
{
  int limit = 10;
  std::atomic<int> finished{0};

  // 两路都已消费末帧后，统一唤醒并回收所有线程。
  void stream_finished()
  {
    if (++finished == 2) request_stop();
  }
};

/// 产生一个可复现的样本。
struct Primary : tact::Module<Host, tact::Timer<1000>, tact::OutPort<int, "MainFrame">>
{
  using Module::Module;

  int frame = 1;
  void run() override
  {
    if (frame > 2 * this->parent().limit) return;
    send<"MainFrame">(int{frame});
    frame += 2;
  }
};

/// 产生一个可复现的样本。
struct Backup : tact::Module<Host, tact::Timer<1000>, tact::OutPort<int, "BackupFrame">>
{
  using Module::Module;

  int frame = 2;
  void run() override
  {
    if (frame > 2 * this->parent().limit) return;
    send<"BackupFrame">(int{frame});
    frame += 2;
  }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Preview : tact::Module<Host, tact::Listen<"MainFrame">,
                              tact::InPort<int, "MainFrame">>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    const auto * input = get<"MainFrame">();
    if (!input || *input == result) return;
    result = *input;
    std::cout << "main=" + std::to_string(result) + "\n" << std::flush;
    if (result == 2 * this->parent().limit - 1) this->parent().stream_finished();
  }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Archive : tact::Module<Host, tact::Listen<"BackupFrame">,
                              tact::InPort<int, "BackupFrame">>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    const auto * input = get<"BackupFrame">();
    if (!input || *input == result) return;
    result = *input;
    std::cout << "backup=" + std::to_string(result) + "\n" << std::flush;
    if (result == 2 * this->parent().limit) this->parent().stream_finished();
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
} // namespace lesson_30_duplicate

#endif // TACT_EXAMPLES_30_DUPLICATE_APPLICATION_HPP
