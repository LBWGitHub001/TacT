#ifndef TACT_CORE_MEMORY_BUS_HPP
#define TACT_CORE_MEMORY_BUS_HPP

#include <optional>
#include <stdexcept>
#include <utility>

#include "tact/core/data/data_handle.hpp"
#include "tact/core/data/timestamp.hpp"
#include "tact/core/diag/format.hpp"
#include "tact/core/memory/imemory.hpp"
#include "tact/core/plugin/scope.hpp"

namespace tact
{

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

  /// 按 t 精确查找。基础 GlobalBus 仅支持精确时间戳匹配；需要插值请使用 `tact::tf`。
  /// @return 句柄或空（查时间缺失，或表空）
  std::optional<DataHandle<Type>> at(Timestamp t) const;

  /// 最新一条的共享所有权句柄。尚未 put 则返回 std::nullopt。
  /// 锁释放后及跨线程传递均安全，零拷贝。
  std::optional<DataHandle<Type>> latest_handle() const;

  /// 最新一条的载荷。尚未 put 则为空。
  ///
  /// 本线程下一次调用同一总线的 latest / value、线程退出或总线销毁前有效。
  /// 其他线程写入不会使指针失效。跨线程传递请持有 at 返回的句柄。
  /// @return 最新载荷，引用与 latest 返回的指针具有相同的有效期；没有则为 nullptr
  const Type * latest() const;

  /// 最新一条的引用。尚未 put 则抛 `logic_error`。
  /// @return 最新载荷
  const Type & value() const
  {
    const Type * p = latest();
    if (p == nullptr) {
      throw std::logic_error("GlobalBus::value 尚未 put");
    }
    return *p;
  }

  /// 只读句柄：`at` / `latest` / `value`。可复制。可由 `const GlobalBus &` 构造。
  ///
  /// 默认可空，在 `init()` 里赋值。只持有一个指针，方法内联转发，热路径开销与
  /// 直接用 Bus 相同。
  class ReadOnly
  {
   public:
    using payload_type = Type;
    using topic_type = Topic;
    using scope_type = Global;

    ReadOnly() = default;
    /// @param bus 被读取的 Bus；句柄不延长其生命周期
    ReadOnly(const GlobalBus & bus) : bus_(&bus) {}

    bool bound() const { return bus_ != nullptr; }

    /// @see GlobalBus::at
    std::optional<DataHandle<Type>> at(Timestamp t) const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").at(t);
    }
    /// @see GlobalBus::latest
    const Type * latest() const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").latest();
    }
    /// @see GlobalBus::latest_handle
    std::optional<DataHandle<Type>> latest_handle() const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").latest_handle();
    }
    /// @see GlobalBus::value
    const Type & value() const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").value();
    }

   private:
    const GlobalBus * bus_ = nullptr;
  };

  /// 只写句柄：只有 `put`。不可复制，可移动：写权限只能转移，不能被复制出第二份。
  ///
  /// 被移走的句柄不能再使用。必须从非 const 的 `GlobalBus &` 构造。默认可空，
  /// 在 `init()` 里赋值。
  class WriteOnly
  {
   public:
    using payload_type = Type;
    using topic_type = Topic;
    using scope_type = Global;

    WriteOnly() = default;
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

    bool bound() const noexcept { return bus_ != nullptr; }

    /// @see GlobalBus::put
    void put(Timestamp t, DataHandle<Type> handle)
    {
      diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").put(t, std::move(handle));
    }
    /// @see GlobalBus::put
    void put(Timestamp t, Type value)
    {
      diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").put(t, std::move(value));
    }

   private:
    GlobalBus * bus_ = nullptr;
  };

  /// 读写句柄：`at` / `latest` / `value` 与 `put` 都有。不可复制，可移动。可降级成 `ReadOnly`，不能升级。
  class ReadWrite
  {
   public:
    using payload_type = Type;
    using topic_type = Topic;
    using scope_type = Global;

    ReadWrite() = default;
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

    bool bound() const noexcept { return bus_ != nullptr; }

    /// 降级成只读句柄。
    operator ReadOnly() const { return bus_ != nullptr ? ReadOnly(*bus_) : ReadOnly(); }

    /// @see GlobalBus::at
    std::optional<DataHandle<Type>> at(Timestamp t) const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").at(t);
    }
    /// @see GlobalBus::latest
    const Type * latest() const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").latest();
    }
    /// @see GlobalBus::latest_handle
    std::optional<DataHandle<Type>> latest_handle() const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").latest_handle();
    }
    /// @see GlobalBus::value
    const Type & value() const
    {
      return diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").value();
    }
    /// @see GlobalBus::put
    void put(Timestamp t, DataHandle<Type> handle)
    {
      diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").put(t, std::move(handle));
    }
    /// @see GlobalBus::put
    void put(Timestamp t, Type value)
    {
      diag::require_bound(bus_, "句柄未绑定或绑定到错误作用域").put(t, std::move(value));
    }

   private:
    GlobalBus * bus_ = nullptr;
  };

 protected:
  /// 只允许 GlobalMemory 构造这一份对象。
  GlobalBus() = default;
};

}  // namespace tact

#endif  // TACT_CORE_MEMORY_BUS_HPP
