#ifndef REFACTOR_FRAMEWORK_MEMORY_BUS_HPP
#define REFACTOR_FRAMEWORK_MEMORY_BUS_HPP

#include <optional>

#include "framework/data/data_handle.hpp"
#include "framework/data/timestamp.hpp"
#include "framework/memory/imemory.hpp"

namespace ckyf
{

template <typename Type, typename Topic>
class GlobalMemory;

/// 跨模块存储访问口。时间表在对应 GlobalMemory 里，二者同一对象。
///
/// 不能单独构造。Application 的 Bank 懒创建 GlobalMemory；用户持 `GlobalBus &`。
///
/// @tparam Type 载荷
/// @tparam Topic 哪一份量
template <typename Type, typename Topic>
class GlobalBus : public IMemory<Type, Topic>
{
 public:
  GlobalBus(const GlobalBus &) = delete;
  GlobalBus & operator=(const GlobalBus &) = delete;

  /// 写入同一对象上 GlobalMemory 的时间表。
  /// @param t 必须 >= 上一次成功 put 的 t，否则不写
  /// @param handle 只读句柄；空句柄忽略
  void put(Timestamp t, DataHandle<Type> handle);

  /// 把值写进时间表。等价于 `put(t, DataHandle<Type>(value))`。
  /// @param t 必须 >= 上一次成功 put 的 t，否则不写
  /// @param value 本拍载荷
  void put(Timestamp t, Type value) { put(t, DataHandle<Type>(std::move(value))); }

  /// 精确匹配 t。
  /// @return 句柄或空（查时间损失）
  std::optional<DataHandle<Type>> at(Timestamp t) const;

 protected:
  /// 只允许 GlobalMemory 构造这一份对象。
  GlobalBus() = default;
};

}  // namespace ckyf

#endif  // REFACTOR_FRAMEWORK_MEMORY_BUS_HPP

#ifndef REFACTOR_FRAMEWORK_MEMORY_SKIP_GLOBAL
#include "framework/memory/global_memory.hpp"
#endif
