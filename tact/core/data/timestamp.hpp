#ifndef TACT_CORE_DATA_TIMESTAMP_HPP
#define TACT_CORE_DATA_TIMESTAMP_HPP

#include <chrono>
#include <cstdint>

namespace tact
{

/// 单调时间戳。默认以纳秒表示，提供 `steady_clock` 采集与基本时间算术。
class Timestamp
{
 public:
  constexpr Timestamp() = default;

  /// @param ns 调用方时钟上的整型时刻
  constexpr explicit Timestamp(std::int64_t ns) noexcept : ns_(ns) {}

  /// @return 当前 `std::chrono::steady_clock` 单调时间戳（纳秒）
  static Timestamp now() noexcept
  {
    const auto d = std::chrono::steady_clock::now().time_since_epoch();
    return Timestamp(std::chrono::duration_cast<std::chrono::nanoseconds>(d).count());
  }

  static constexpr Timestamp from_ns(std::int64_t ns) noexcept { return Timestamp(ns); }
  static constexpr Timestamp from_us(std::int64_t us) noexcept { return Timestamp(us * 1000LL); }
  static constexpr Timestamp from_ms(std::int64_t ms) noexcept
  {
    return Timestamp(ms * 1000000LL);
  }
  static constexpr Timestamp from_s(double s) noexcept
  {
    return Timestamp(static_cast<std::int64_t>(s * 1000000000.0));
  }

  /// @return 构造时传入的整型时刻（纳秒）
  constexpr std::int64_t ns() const noexcept { return ns_; }
  constexpr double us() const noexcept { return static_cast<double>(ns_) / 1e3; }
  constexpr double ms() const noexcept { return static_cast<double>(ns_) / 1e6; }
  constexpr double s() const noexcept { return static_cast<double>(ns_) / 1e9; }

  /// @return 相对于参考时刻 `ref` 的帧龄（`ref - *this`）
  constexpr std::chrono::nanoseconds age(Timestamp ref) const noexcept
  {
    return std::chrono::nanoseconds(ref.ns_ - ns_);
  }

  /// @return 相对于当前 `Timestamp::now()` 的帧龄
  std::chrono::nanoseconds age() const noexcept { return age(now()); }

  constexpr double age_ms(Timestamp ref) const noexcept
  {
    return static_cast<double>(ref.ns_ - ns_) / 1e6;
  }

  double age_ms() const noexcept { return age_ms(now()); }

 private:
  std::int64_t ns_ = 0;

  friend constexpr bool operator==(Timestamp a, Timestamp b) noexcept { return a.ns_ == b.ns_; }
  friend constexpr bool operator!=(Timestamp a, Timestamp b) noexcept { return a.ns_ != b.ns_; }
  friend constexpr bool operator<(Timestamp a, Timestamp b) noexcept { return a.ns_ < b.ns_; }
  friend constexpr bool operator<=(Timestamp a, Timestamp b) noexcept { return a.ns_ <= b.ns_; }
  friend constexpr bool operator>(Timestamp a, Timestamp b) noexcept { return a.ns_ > b.ns_; }
  friend constexpr bool operator>=(Timestamp a, Timestamp b) noexcept { return a.ns_ >= b.ns_; }

  friend constexpr std::chrono::nanoseconds operator-(Timestamp a, Timestamp b) noexcept
  {
    return std::chrono::nanoseconds(a.ns_ - b.ns_);
  }
  friend constexpr Timestamp operator+(Timestamp a, std::chrono::nanoseconds d) noexcept
  {
    return Timestamp(a.ns_ + d.count());
  }
  friend constexpr Timestamp operator-(Timestamp a, std::chrono::nanoseconds d) noexcept
  {
    return Timestamp(a.ns_ - d.count());
  }
};

}  // namespace tact

#endif  // TACT_CORE_DATA_TIMESTAMP_HPP
