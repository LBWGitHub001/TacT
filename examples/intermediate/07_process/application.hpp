#ifndef TACT_EXAMPLES_07_PROCESS_APPLICATION_HPP
#define TACT_EXAMPLES_07_PROCESS_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_07_process
{
using Host = tact::Application<>;

struct Detector;
/// 同步过程不持有端口，调用者提供当前帧的观测值。
struct Correct : tact::Process<Detector>
{
  using Process::Process;
  /// @param pixel 原始横坐标
  /// @return 相对图像中心的偏移量
  int offset(int pixel) const { return pixel - 320; }
};

/// 同一线程内直接传值。
struct Detector : tact::Module<Host, tact::SelfTrigger>
{
  using Module::Module;
  Correct correct{*this};
  int error = 0;
  void run() override { error = correct.offset(327); }
};

/// 由 Module 同步调用 Process。
struct Application : Host
{
  Detector detector{*this};
};

}  // namespace lesson_07_process

#endif  // TACT_EXAMPLES_07_PROCESS_APPLICATION_HPP
