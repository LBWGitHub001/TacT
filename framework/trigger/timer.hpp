#ifndef REFACTOR_FRAMEWORK_TRIGGER_TIMER_HPP
#define REFACTOR_FRAMEWORK_TRIGGER_TIMER_HPP

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <ratio>

#include "framework/trigger/triggers.hpp"

namespace refactor
{

/// 周期自触发。周期写在类型上：`Timer<2>` 为 2ms，`Timer<1, std::ratio<1>>` 为 1s。
///
/// 默认单位是 `std::milli`（和 `2ms` / `std::chrono::milliseconds` 同一套 period）。
/// `wait` 睡满一个周期，或被 `request_stop` 叫醒。给 Module 当 Trig 用，`run()` 里不要再 sleep。
///
/// @tparam Count 周期长度
/// @tparam Period `std::ratio`，默认毫秒
template <std::intmax_t Count, typename Period = std::milli>
class Timer : public SelfTrigger
{
  static_assert(Count > 0, "Timer 周期必须为正");

 public:
  using duration = std::chrono::duration<std::intmax_t, Period>;

  /// @return 写在类型上的周期（`Count` 个 `Period`）
  static constexpr duration period() { return duration{Count}; }

  Timer() = default;

  /// 等到一个周期结束，或 request_stop。
  void wait()
  {
    std::unique_lock<std::mutex> lock(mu_);
    cv_.wait_for(lock, period(), [this] { return stop_.load(); });
  }

  /// 置停并叫醒正在 wait 的线程，避免睡满一个周期才停。
  void request_stop()
  {
    ITrigger::request_stop();
    cv_.notify_all();
  }

 private:
  std::mutex mu_;
  std::condition_variable cv_;
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_TRIGGER_TIMER_HPP
