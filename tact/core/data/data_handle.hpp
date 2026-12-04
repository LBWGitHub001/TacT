#ifndef TACT_CORE_DATA_DATA_HANDLE_HPP
#define TACT_CORE_DATA_DATA_HANDLE_HPP

#include <memory>
#include <utility>

namespace tact
{

/// 只读载荷句柄。Port 槽与 Memory 共享同一形状；零拷贝指共享所有权而非复制 T。
///
/// @tparam T 载荷类型
template <typename T>
class DataHandle
{
 public:
  DataHandle() = default;

  /// 把右值移进共享块。之后只共享所有权，不拷 `T`。
  /// @param value 要托管的载荷
  explicit DataHandle(T value) : ptr_(std::make_shared<const T>(std::move(value))) {}

  /// @return 是否持有载荷
  explicit operator bool() const { return static_cast<bool>(ptr_); }

  /// @return 载荷指针；空句柄为 nullptr
  const T * get() const { return ptr_.get(); }

  const T & operator*() const { return *ptr_; }
  const T * operator->() const { return ptr_.get(); }

 private:
  std::shared_ptr<const T> ptr_;
};

}  // namespace tact

#endif  // TACT_CORE_DATA_DATA_HANDLE_HPP
