#ifndef TACT_CORE_DIAG_RUNTIME_STATS_HPP
#define TACT_CORE_DIAG_RUNTIME_STATS_HPP

#include <atomic>
#include <cstdint>

#ifndef TACT_RUNTIME_STATS
#define TACT_RUNTIME_STATS 0
#endif

namespace tact::diag
{

/// 可选运行统计。`TACT_RUNTIME_STATS=0` 时方法为空操作。
struct RuntimeStats
{
  std::atomic<std::uint64_t> publish_count{0};
  std::atomic<std::uint64_t> consume_count{0};
  std::atomic<std::uint64_t> skip_count{0};

  void on_publish()
  {
#if TACT_RUNTIME_STATS
    publish_count.fetch_add(1, std::memory_order_relaxed);
#endif
  }

  /// @param previous 上次读到的发布代数；0 表示尚未消费
  /// @param current 本次读到的发布代数
  void on_consume(std::uint64_t previous, std::uint64_t current)
  {
#if TACT_RUNTIME_STATS
    if (current == 0 || current == previous) {
      return;
    }
    consume_count.fetch_add(1, std::memory_order_relaxed);
    if (previous != 0 && current > previous + 1) {
      skip_count.fetch_add(current - previous - 1, std::memory_order_relaxed);
    }
#endif
    (void)previous;
    (void)current;
  }
};

}  // namespace tact::diag

#endif  // TACT_CORE_DIAG_RUNTIME_STATS_HPP
