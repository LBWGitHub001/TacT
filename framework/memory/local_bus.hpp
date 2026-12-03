#ifndef REFACTOR_FRAMEWORK_MEMORY_LOCAL_BUS_HPP
#define REFACTOR_FRAMEWORK_MEMORY_LOCAL_BUS_HPP

#include <stdexcept>
#include <utility>

#include "framework/data/data_handle.hpp"
#include "framework/memory/imemory.hpp"

namespace ckyf
{

template <typename Type, typename Topic>
class LocalMemory;

/// 模块内存储访问口。槽在对应 LocalMemory 里，二者同一对象。
///
/// 不能单独构造。Module 的 Bank 懒创建 LocalMemory；用户持 `LocalBus &`。
///
/// @tparam Type 载荷
/// @tparam Topic 哪一份量
template <typename Type, typename Topic>
class LocalBus : public IMemory<Type, Topic>
{
 public:
  LocalBus(const LocalBus &) = delete;
  LocalBus & operator=(const LocalBus &) = delete;

  /// 覆盖当前槽。空句柄使 get 为空。
  /// @param handle 只读句柄
  void put(DataHandle<Type> handle);

  /// 把值写进当前槽。等价于 `put(DataHandle<Type>(value))`。
  /// @param value 本拍状态
  void put(Type value) { put(DataHandle<Type>(std::move(value))); }

  /// @return 当前值；尚未 put 过为空
  const Type * get() const;

  /// 当前值的引用。尚未 put 则抛 `logic_error`，不会给出空引用。
  /// @return 当前槽里的载荷
  const Type & value() const
  {
    const Type * p = get();
    if (p == nullptr) {
      throw std::logic_error("LocalBus::value 尚未 put");
    }
    return *p;
  }

  /// 有值则拷一份，否则返回 fallback。FSM 上一拍常用。
  /// @param fallback 尚未 put 时的默认值
  /// @return 当前值或 fallback
  Type get_or(Type fallback) const
  {
    const Type * p = get();
    return p == nullptr ? std::move(fallback) : *p;
  }

 protected:
  /// 只允许 LocalMemory 构造这一份对象。
  LocalBus() = default;
};

}  // namespace ckyf

#endif  // REFACTOR_FRAMEWORK_MEMORY_LOCAL_BUS_HPP

#ifndef REFACTOR_FRAMEWORK_MEMORY_SKIP_LOCAL
#include "framework/memory/local_memory.hpp"
#endif
