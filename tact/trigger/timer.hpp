#ifndef TACT_TRIGGER_TIMER_HPP
#define TACT_TRIGGER_TIMER_HPP

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <ratio>
#include <type_traits>

#include "tact/core/trigger/triggers.hpp"

namespace tact
{
namespace timer_detail
{

/// 是否是 `std::ratio` 特化。
template <typename>
struct is_ratio : std::false_type
{};

template <std::intmax_t Num, std::intmax_t Den>
struct is_ratio<std::ratio<Num, Den>> : std::true_type
{};

/// chrono duration 带 nested `period` / `rep`，ratio 没有。
template <typename T, typename = void>
struct is_chrono_duration : std::false_type
{};

template <typename T>
struct is_chrono_duration<T, std::void_t<typename T::period, typename T::rep>>
    : std::true_type
{};

/// 把 Period 收成 `std::ratio`。duration 取 `T::period`，否则必须自己就是 ratio。
/// 不用 `conditional_t`：它会实例化两个分支，ratio 没有 nested `period`。
template <typename Period, bool = is_chrono_duration<Period>::value>
struct period_ratio
{
  static_assert(
    is_ratio<Period>::value,
    "Timer Period 必须是 std::ratio 或 std::chrono::duration。"
    "20ms 写成 Timer<20>、Timer<20, std::milli> 或 Timer<20, std::chrono::milliseconds>；"
    "1s 写成 Timer<1, std::ratio<1>> 或 Timer<1, std::chrono::seconds>");

  using type = Period;
};

template <typename Period>
struct period_ratio<Period, true>
{
  using type = typename Period::period;
};

}  // namespace timer_detail

/// 周期自触发。周期写在类型上：`Timer<2>` 为 2ms，`Timer<1, std::ratio<1>>` 为 1s。
///
/// 默认单位是 `std::milli`（和 `2ms` / `std::chrono::milliseconds` 同一套 period）。
/// 第二参数可以是 `std::ratio`，也可以是 `std::chrono::milliseconds` 这类 duration。
/// `wait` 睡满一个周期，或被 `request_stop` 叫醒。给 Module 当 Trig 用，`run()` 里不要再 sleep。
/// 用户 `run()` 读周期必须写 `this->Trigger::period()`，标清来自 Trigger，不要只写 `this->period()`。
///
/// @tparam Count 周期长度
/// @tparam Period `std::ratio` 或 chrono duration，默认毫秒
template <std::intmax_t Count, typename Period = std::milli>
class Timer : public SelfTrigger
{
  static_assert(Count > 0, "[TACT-E2004] Timer 周期不为正");

 public:
  using ratio = typename timer_detail::period_ratio<Period>::type;
  using duration = std::chrono::duration<std::intmax_t, ratio>;

  /// @return 写在类型上的周期（`Count` 个 `ratio`）
  /// @note 用户 Module 的 `run()` 必须写成 `this->Trigger::period()`。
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
    {
      // 与 wait 共用互斥量，避免在检查谓词和进入等待之间丢失通知。
      std::lock_guard<std::mutex> lock(mu_);
      ITrigger::request_stop();
    }
    cv_.notify_all();
  }

 private:
  std::mutex mu_;
  std::condition_variable cv_;
};

}  // namespace tact

#endif  // TACT_TRIGGER_TIMER_HPP
