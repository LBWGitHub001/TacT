#ifndef TACT_PORT_OUT_PORT_HPP
#define TACT_PORT_OUT_PORT_HPP

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <utility>

#include "tact/core/check/port_traits.hpp"
#include "tact/core/data/data_handle.hpp"
#include "tact/core/data/topic.hpp"
#include "tact/core/diag/runtime_stats.hpp"
#include "tact/core/port/doorbell.hpp"
#include "tact/core/port/iport.hpp"
#include "tact/port/port_bank.hpp"

namespace tact
{

template <typename Type, typename Topic>
class TypedInPort;

template <typename... Ports>
class enable_port;

/// 流水线输出端实现。公共别名是 `OutPort<Type, "Name">`。
///
/// @tparam Type 载荷
/// @tparam Topic 谁连谁
template <typename Type, typename Topic>
class TypedOutPort : public IPort<Type, Topic>
{
  template <typename T, typename TopicT>
  friend class TypedInPort;
  template <typename... Ports>
  friend class enable_port;

 public:
  TypedOutPort() = default;
  TypedOutPort(const TypedOutPort &) = delete;
  TypedOutPort & operator=(const TypedOutPort &) = delete;

  /// 从本实例的接线表注销，避免悬空 In 还指着已销毁的槽。
  ~TypedOutPort()
  {
    if (bank_ != nullptr) {
      bank_->unregister_out(*this);
      bank_ = nullptr;
    }
  }

  /// 把右值移进槽。覆盖最新，叫醒等待的 In。不拷 `Type`。
  /// @param value 本拍载荷
  void send(Type && value) { publish(DataHandle<Type>(std::move(value))); }

  /// 只移交句柄。多路 `send` 同一句柄则共享一份 `Type`。
  /// @param handle 已有载荷
  void send(DataHandle<Type> handle) { publish(std::move(handle)); }

  /// 从左值拷进槽。会拷 `Type`，请改 `std::move` 或 `DataHandle`。
  /// @param value 本拍载荷
#if !defined(TACT_DIAGNOSTICS_OFF)
  [[deprecated("[TACT-W1001] send 拷贝了 T，请 std::move 或送 DataHandle")]]
#endif
  void send(const Type & value)
  {
    publish(DataHandle<Type>(Type(value)));
  }

  /// 当前输出端是否已连接订阅者（InPort）。无订阅者时可跳过昂贵的调试载荷构造。
  bool has_subscriber() const noexcept { return has_in_.load(std::memory_order_acquire); }

  /// 登记到 Application 的 PortBank。两端齐了就 attach。
  ///
  /// @tparam Host 带 PortBank 的 Application
  /// @param host 本 Application
  template <typename Host>
  void bind(Host & host)
  {
    bind_with_strictness(host, false);
  }

  /// 等到 generation > last，或 request_stop。
  /// @param last 上次见到的代数
  void wait_until(std::uint64_t last)
  {
    std::unique_lock<std::mutex> lock(mu_);
    cv_.wait(lock, [&] { return stop_ || generation_ > last; });
  }

  /// 唤醒正在 wait_until 的线程，供停机。
  void stop_wait()
  {
    {
      std::lock_guard<std::mutex> lock(mu_);
      stop_ = true;
    }
    cv_.notify_all();
  }

  /// 挂接或解除多输入触发器共享门铃。
  void set_doorbell(Doorbell * db)
  {
    std::lock_guard<std::mutex> lock(mu_);
    doorbell_ = db;
  }

#if TACT_RUNTIME_STATS
  const diag::RuntimeStats & stats() const { return stats_; }
#endif

 protected:
  template <typename Host>
  void bind_with_strictness(Host & host, bool strict)
  {
    auto & bank = static_cast<PortBank &>(host);
    if (bank_ != nullptr && bank_ != &bank) {
      throw std::logic_error("端口已绑定到其他 Application");
    }
    // 登记可能因 Topic 冲突抛出异常，成功后才能更新析构时使用的指针。
    bank.register_out(*this, strict);
    bank_ = &bank;
  }

 private:
  friend class PortBank;

  void set_connected(bool connected) noexcept
  {
    has_in_.store(connected, std::memory_order_release);
  }

  void publish(DataHandle<Type> handle)
  {
    Doorbell * db = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      handle_ = std::move(handle);
      ++generation_;
      db = doorbell_;
#if TACT_RUNTIME_STATS
      stats_.on_publish();
#endif
    }
    cv_.notify_all();
    if (db != nullptr) {
      db->ring();
    }
  }

  struct Snapshot
  {
    DataHandle<Type> handle;
    std::uint64_t generation = 0;
  };

  Snapshot snapshot() const
  {
    std::lock_guard<std::mutex> lock(mu_);
    return {handle_, generation_};
  }

  DataHandle<Type> handle() const { return snapshot().handle; }

  std::uint64_t generation() const { return snapshot().generation; }

  PortBank * bank_ = nullptr;
  mutable std::mutex mu_;
  std::condition_variable cv_;
  DataHandle<Type> handle_;
  std::uint64_t generation_ = 0;
  Doorbell * doorbell_ = nullptr;
  std::atomic<bool> has_in_{false};
  bool stop_ = false;
#if TACT_RUNTIME_STATS
  diag::RuntimeStats stats_;
#endif
};

/// 强制要求订阅者的流式输出端实现。公共别名是 `StrictOutPort<Type, "Name">`。
/// 与 `OutPort` 行为完全相同，但缺少匹配 `InPort` 时在编译期与启动期均报 `[TACT-E1002]`。
template <typename Type, typename Topic>
class TypedStrictOutPort : public TypedOutPort<Type, Topic>
{
 public:
  TypedStrictOutPort() = default;
  TypedStrictOutPort(const TypedStrictOutPort &) = delete;
  TypedStrictOutPort & operator=(const TypedStrictOutPort &) = delete;

  template <typename Host>
  void bind(Host & host)
  {
    this->bind_with_strictness(host, true);
  }
};

namespace check_detail
{

template <typename Type, typename Topic>
struct IsOutPort<TypedOutPort<Type, Topic>> : std::true_type
{};

template <typename Type, typename Topic>
struct IsStreamPort<TypedOutPort<Type, Topic>> : std::true_type
{};

template <typename Type, typename Topic>
struct IsOutPort<TypedStrictOutPort<Type, Topic>> : std::true_type
{};

template <typename Type, typename Topic>
struct IsStreamPort<TypedStrictOutPort<Type, Topic>> : std::true_type
{};

template <typename Type, typename Topic>
struct IsStrictOutPort<TypedStrictOutPort<Type, Topic>> : std::true_type
{};

}  // namespace check_detail

template <typename Type, FixedString Name>
using OutPort = TypedOutPort<Type, Topic<Name>>;

template <typename Type, FixedString Name>
using StrictOutPort = TypedStrictOutPort<Type, Topic<Name>>;

}  // namespace tact

#endif  // TACT_PORT_OUT_PORT_HPP
