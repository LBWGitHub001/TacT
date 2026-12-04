#ifndef REFACTOR_FRAMEWORK_MEMORY_BUS_HPP
#define REFACTOR_FRAMEWORK_MEMORY_BUS_HPP

#include <optional>
#include <utility>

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

  /// 只读句柄：只有 `at`。可复制。可由 `const GlobalBus &` 构造。
  ///
  /// 只持有一个指针，方法内联转发，热路径开销与直接用 Bus 相同。
  class ReadOnly
  {
   public:
    /// @param bus 被读取的 Bus；句柄不延长其生命周期
    ReadOnly(const GlobalBus & bus) : bus_(&bus) {}

    /// @see GlobalBus::at
    std::optional<DataHandle<Type>> at(Timestamp t) const { return bus_->at(t); }

   private:
    const GlobalBus * bus_;
  };

  /// 只写句柄：只有 `put`。不可复制，可移动：写权限只能转移，不能被复制出第二份。
  ///
  /// 被移走的句柄不能再使用。必须从非 const 的 `GlobalBus &` 构造。
  class WriteOnly
  {
   public:
    /// @param bus 被写入的 Bus；句柄不延长其生命周期
    WriteOnly(GlobalBus & bus) : bus_(&bus) {}
    WriteOnly(const GlobalBus &) = delete;

    WriteOnly(const WriteOnly &) = delete;
    WriteOnly & operator=(const WriteOnly &) = delete;
    WriteOnly(WriteOnly && other) noexcept : bus_(other.bus_) { other.bus_ = nullptr; }
    WriteOnly & operator=(WriteOnly && other) noexcept
    {
      bus_ = other.bus_;
      other.bus_ = nullptr;
      return *this;
    }

    /// @see GlobalBus::put
    void put(Timestamp t, DataHandle<Type> handle) { bus_->put(t, std::move(handle)); }
    /// @see GlobalBus::put
    void put(Timestamp t, Type value) { bus_->put(t, std::move(value)); }

   private:
    GlobalBus * bus_;
  };

  /// 读写句柄：`at` 与 `put` 都有。不可复制，可移动。可降级成 `ReadOnly`，不能升级。
  class ReadWrite
  {
   public:
    /// @param bus 被读写的 Bus；句柄不延长其生命周期
    ReadWrite(GlobalBus & bus) : bus_(&bus) {}
    ReadWrite(const GlobalBus &) = delete;

    ReadWrite(const ReadWrite &) = delete;
    ReadWrite & operator=(const ReadWrite &) = delete;
    ReadWrite(ReadWrite && other) noexcept : bus_(other.bus_) { other.bus_ = nullptr; }
    ReadWrite & operator=(ReadWrite && other) noexcept
    {
      bus_ = other.bus_;
      other.bus_ = nullptr;
      return *this;
    }

    /// 降级成只读句柄。
    operator ReadOnly() const { return ReadOnly(*bus_); }

    /// @see GlobalBus::at
    std::optional<DataHandle<Type>> at(Timestamp t) const { return bus_->at(t); }
    /// @see GlobalBus::put
    void put(Timestamp t, DataHandle<Type> handle) { bus_->put(t, std::move(handle)); }
    /// @see GlobalBus::put
    void put(Timestamp t, Type value) { bus_->put(t, std::move(value)); }

   private:
    GlobalBus * bus_;
  };

 protected:
  /// 只允许 GlobalMemory 构造这一份对象。
  GlobalBus() = default;
};

}  // namespace ckyf

#endif  // REFACTOR_FRAMEWORK_MEMORY_BUS_HPP

#ifndef REFACTOR_FRAMEWORK_MEMORY_SKIP_GLOBAL
#include "framework/memory/global_memory.hpp"
#endif
