#ifndef REFACTOR_FRAMEWORK_TRIGGER_TIMER_HPP
#define REFACTOR_FRAMEWORK_TRIGGER_TIMER_HPP

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <utility>

#include "framework/trigger/triggers.hpp"

namespace refactor
{

/// 周期自触发。`wait` 睡满一个 period，或被 `request_stop` 叫醒。
///
/// 默认周期是 `Duration{1}`。`Timer<std::chrono::milliseconds>` 即 1ms。
/// 给 `Module` 当 Trig 用：阻塞在 Trigger 上，`run()` 里不要再 sleep。
///
/// @tparam Duration `std::chrono::duration` 特化
template <typename Duration>
class Timer : public SelfTrigger
{
 public:
  Timer() = default;

  /// @param period 两次 wait 返回之间的最短间隔
  explicit Timer(Duration period) : period_(std::move(period)) {}

  /// @param period 新的周期
  void set_period(Duration period) { period_ = std::move(period); }

  /// @return 当前周期
  Duration period() const { return period_; }

  /// 等到一个周期结束，或 request_stop。
  void wait()
  {
    std::unique_lock<std::mutex> lock(mu_);
    cv_.wait_for(lock, period_, [this] { return stop_.load(); });
  }

  /// 置停并叫醒正在 wait 的线程，避免睡满一个周期才停。
  void request_stop()
  {
    ITrigger::request_stop();
    cv_.notify_all();
  }

 private:
  Duration period_{Duration{1}};
  std::mutex mu_;
  std::condition_variable cv_;
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_TRIGGER_TIMER_HPP
