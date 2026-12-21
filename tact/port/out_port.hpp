#ifndef TACT_PORT_OUT_PORT_HPP
#define TACT_PORT_OUT_PORT_HPP

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <utility>

#include "tact/core/check/port_traits.hpp"
#include "tact/core/data/data_handle.hpp"
#include "tact/core/data/topic.hpp"
#include "tact/core/diag/runtime_stats.hpp"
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

  /// 登记到 Application 的 PortBank。两端齐了就 attach。
  ///
  /// @tparam Host 带 PortBank 的 Application
  /// @param host 本 Application
  template <typename Host>
  void bind(Host & host)
  {
    auto & bank = static_cast<PortBank &>(host);
    if (bank_ != nullptr && bank_ != &bank) {
      throw std::logic_error("端口已绑定到其他 Application");
    }
    // 登记可能因 Topic 冲突抛出异常，成功后才能更新析构时使用的指针。
    bank.register_out(*this);
    bank_ = &bank;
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

#if TACT_RUNTIME_STATS
  const diag::RuntimeStats & stats() const { return stats_; }
#endif

 private:
  void publish(DataHandle<Type> handle)
  {
    {
      std::lock_guard<std::mutex> lock(mu_);
      handle_ = std::move(handle);
      ++generation_;
#if TACT_RUNTIME_STATS
      stats_.on_publish();
#endif
    }
    cv_.notify_all();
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
  bool stop_ = false;
#if TACT_RUNTIME_STATS
  diag::RuntimeStats stats_;
#endif
};

namespace check_detail
{

template <typename Type, typename Topic>
struct IsOutPort<TypedOutPort<Type, Topic>> : std::true_type
{};

template <typename Type, typename Topic>
struct IsStreamPort<TypedOutPort<Type, Topic>> : std::true_type
{};

}  // namespace check_detail

template <typename Type, FixedString Name>
using OutPort = TypedOutPort<Type, Topic<Name>>;

}  // namespace tact

#endif  // TACT_PORT_OUT_PORT_HPP
