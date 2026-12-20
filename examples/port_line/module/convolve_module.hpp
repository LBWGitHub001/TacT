#ifndef REFACTOR_EXAMPLES_PORT_LINE_CONVOLVE_MODULE_HPP
#define REFACTOR_EXAMPLES_PORT_LINE_CONVOLVE_MODULE_HPP

#include <array>
#include <atomic>
#include <cstddef>

#include "tact/tact.hpp"
#include "types.hpp"

namespace port_line
{

struct Application;

/// 与固定核做 FIR，结果打印到屏幕。链尾无 OutPort。
struct ConvolveModule : tact::Module<
                          Application,
                          tact::InputTrigger<tact::Topic<"LpfToConv">>,
                          tact::InPort<Sample, tact::Topic<"LpfToConv">>>
{
  using Base = tact::Module<
    Application,
    tact::InputTrigger<tact::Topic<"LpfToConv">>,
    tact::InPort<Sample, tact::Topic<"LpfToConv">>>;

  static constexpr std::size_t kTap = 5;

  /// @param parent 装配根
  explicit ConvolveModule(Application & parent);

  void run() override;

  // 主线程会在工作线程运行期间查询进度。
  std::atomic<int> count{0};
  float last = 0;

 private:
  std::array<float, kTap> kernel_{{0.2f, 0.2f, 0.2f, 0.2f, 0.2f}};
  std::array<float, kTap> delay_{};
  std::size_t head_ = 0;
};

}  // namespace port_line

#endif  // REFACTOR_EXAMPLES_PORT_LINE_CONVOLVE_MODULE_HPP
