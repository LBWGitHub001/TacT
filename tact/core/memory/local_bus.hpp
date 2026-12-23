#ifndef TACT_CORE_MEMORY_LOCAL_BUS_HPP
#define TACT_CORE_MEMORY_LOCAL_BUS_HPP

#include <stdexcept>
#include <utility>

#include "tact/core/data/data_handle.hpp"
#include "tact/core/diag/format.hpp"
#include "tact/core/memory/imemory.hpp"
#include "tact/core/plugin/scope.hpp"

namespace tact
{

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

  /// 只读句柄：只有 `get` / `value` / `get_or`。可复制。可由 `const LocalBus &` 构造。
  ///
  /// 默认可空，在 `init()` 里赋值。只持有一个指针，方法内联转发，热路径开销与
  /// 直接用 Bus 相同。
  class ReadOnly
  {
   public:
    using payload_type = Type;
    using topic_type = Topic;
    using scope_type = Local;

    ReadOnly() = default;
    /// @param bus 被读取的 Bus；句柄不延长其生命周期
    ReadOnly(const LocalBus & bus) : bus_(&bus) {}

    bool bound() const noexcept { return bus_ != nullptr; }

    /// @see LocalBus::get
    const Type * get() const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").get();
    }
    /// @see LocalBus::value
    const Type & value() const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").value();
    }
    /// @see LocalBus::get_or
    Type get_or(Type fallback) const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域")
        .get_or(std::move(fallback));
    }

   private:
    const LocalBus * bus_ = nullptr;
  };

  /// 只写句柄：只有 `put`。不可复制，可移动：写权限只能转移，不能被复制出第二份。
  ///
  /// 被移走的句柄不能再使用。必须从非 const 的 `LocalBus &` 构造。默认可空，
  /// 在 `init()` 里赋值。
  class WriteOnly
  {
   public:
    using payload_type = Type;
    using topic_type = Topic;
    using scope_type = Local;

    WriteOnly() = default;
    /// @param bus 被写入的 Bus；句柄不延长其生命周期
    WriteOnly(LocalBus & bus) : bus_(&bus) {}
    WriteOnly(const LocalBus &) = delete;

    WriteOnly(const WriteOnly &) = delete;
    WriteOnly & operator=(const WriteOnly &) = delete;
    WriteOnly(WriteOnly && other) noexcept : bus_(other.bus_) { other.bus_ = nullptr; }
    WriteOnly & operator=(WriteOnly && other) noexcept
    {
      bus_ = other.bus_;
      other.bus_ = nullptr;
      return *this;
    }

    bool bound() const noexcept { return bus_ != nullptr; }

    /// @see LocalBus::put
    void put(DataHandle<Type> handle)
    {
      diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").put(std::move(handle));
    }
    /// @see LocalBus::put
    void put(Type value)
    {
      diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").put(std::move(value));
    }

   private:
    LocalBus * bus_ = nullptr;
  };

  /// 读写句柄：读写方法都有。不可复制，可移动。可降级成 `ReadOnly`，不能升级。
  class ReadWrite
  {
   public:
    using payload_type = Type;
    using topic_type = Topic;
    using scope_type = Local;

    ReadWrite() = default;
    /// @param bus 被读写的 Bus；句柄不延长其生命周期
    ReadWrite(LocalBus & bus) : bus_(&bus) {}
    ReadWrite(const LocalBus &) = delete;

    ReadWrite(const ReadWrite &) = delete;
    ReadWrite & operator=(const ReadWrite &) = delete;
    ReadWrite(ReadWrite && other) noexcept : bus_(other.bus_) { other.bus_ = nullptr; }
    ReadWrite & operator=(ReadWrite && other) noexcept
    {
      bus_ = other.bus_;
      other.bus_ = nullptr;
      return *this;
    }

    bool bound() const noexcept { return bus_ != nullptr; }

    /// 降级成只读句柄。
    operator ReadOnly() const { return bus_ != nullptr ? ReadOnly(*bus_) : ReadOnly(); }

    const Type * get() const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").get();
    }
    /// @see LocalBus::value
    const Type & value() const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").value();
    }
    /// @see LocalBus::get_or
    Type get_or(Type fallback) const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域")
        .get_or(std::move(fallback));
    }
    /// @see LocalBus::put
    void put(DataHandle<Type> handle)
    {
      diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").put(std::move(handle));
    }
    /// @see LocalBus::put
    void put(Type value)
    {
      diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").put(std::move(value));
    }

   private:
    LocalBus * bus_ = nullptr;
  };

 protected:
  /// 只允许 LocalMemory 构造这一份对象。
  LocalBus() = default;
};

}  // namespace tact

#endif  // TACT_CORE_MEMORY_LOCAL_BUS_HPP
