#ifndef REFACTOR_FRAMEWORK_MEMORY_LOCAL_BUS_HPP
#define REFACTOR_FRAMEWORK_MEMORY_LOCAL_BUS_HPP

#include "framework/data/data_handle.hpp"
#include "framework/memory/imemory.hpp"

namespace refactor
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

  /// 覆盖当前句柄。
  /// @param handle 只读句柄；空句柄使 get 为空
  void put(DataHandle<Type> handle);

  /// @return 当前值；尚未 put 过为空
  const Type * get() const;

 protected:
  /// 只允许 LocalMemory 构造这一份对象。
  LocalBus() = default;
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_MEMORY_LOCAL_BUS_HPP

#ifndef REFACTOR_FRAMEWORK_MEMORY_SKIP_LOCAL
#include "framework/memory/local_memory.hpp"
#endif
