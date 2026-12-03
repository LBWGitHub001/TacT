#ifndef REFACTOR_FRAMEWORK_DATA_TIMESTAMP_HPP
#define REFACTOR_FRAMEWORK_DATA_TIMESTAMP_HPP

#include <cstdint>

namespace refactor
{

/// 单调时间戳。单位由调用方约定（常用纳秒），框架只比较大小。
class Timestamp
{
 public:
  Timestamp() = default;

  /// @param ns 调用方时钟上的整型时刻
  explicit Timestamp(std::int64_t ns) : ns_(ns) {}

  /// @return 构造时传入的整型时刻
  std::int64_t ns() const { return ns_; }

 private:
  std::int64_t ns_ = 0;

  friend bool operator==(Timestamp a, Timestamp b) { return a.ns_ == b.ns_; }
  friend bool operator!=(Timestamp a, Timestamp b) { return a.ns_ != b.ns_; }
  friend bool operator<(Timestamp a, Timestamp b) { return a.ns_ < b.ns_; }
  friend bool operator<=(Timestamp a, Timestamp b) { return a.ns_ <= b.ns_; }
  friend bool operator>(Timestamp a, Timestamp b) { return a.ns_ > b.ns_; }
  friend bool operator>=(Timestamp a, Timestamp b) { return a.ns_ >= b.ns_; }
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_DATA_TIMESTAMP_HPP
