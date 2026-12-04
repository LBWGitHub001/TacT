#ifndef TACT_PORT_OUT_PORT_HPP
#define TACT_PORT_OUT_PORT_HPP

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <utility>

#include "tact/core/check/port_traits.hpp"
#include "tact/core/data/data_handle.hpp"
#include "tact/core/port/iport.hpp"
#include "tact/port/port_bank.hpp"

namespace tact
{

template <typename Type, typename Topic>
class InPort;

template <typename... Ports>
class enable_port;

/// 流水线输出端。持有当前槽。覆盖最新，不等待对端。
///
/// @tparam Type 载荷
/// @tparam Topic 谁连谁
template <typename Type, typename Topic>
class OutPort : public IPort<Type, Topic>
{
  template <typename T, typename TopicT>
  friend class InPort;
  template <typename... Ports>
  friend class enable_port;

 public:
  OutPort() = default;
  OutPort(const OutPort &) = delete;
  OutPort & operator=(const OutPort &) = delete;

  /// 从本实例的接线表注销，避免悬空 In 还指着已销毁的槽。
  ~OutPort()
  {
    if (bank_ != nullptr) {
      bank_->unregister_out(*this);
      bank_ = nullptr;
    }
  }

  /// 写入当前槽并增加 generation，叫醒等待的 In。覆盖策略：只留最新一份。
  /// @param value 本拍载荷；会移进槽里的 DataHandle
  void send(Type value)
  {
    {
      std::lock_guard<std::mutex> lock(mu_);
      handle_ = DataHandle<Type>(std::move(value));
      ++generation_;
    }
    cv_.notify_all();
  }

  /// 登记到 Application 的 PortBank。两端齐了就 attach。
  ///
  /// @tparam Host 带 PortBank 的 Application
  /// @param host 本 Application
  template <typename Host>
  void bind(Host & host)
  {
    auto & bank = static_cast<PortBank &>(host);
    bank_ = &bank;
    bank.register_out(*this);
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

 private:
  DataHandle<Type> handle() const
  {
    std::lock_guard<std::mutex> lock(mu_);
    return handle_;
  }

  std::uint64_t generation() const
  {
    std::lock_guard<std::mutex> lock(mu_);
    return generation_;
  }

  PortBank * bank_ = nullptr;
  mutable std::mutex mu_;
  std::condition_variable cv_;
  DataHandle<Type> handle_;
  std::uint64_t generation_ = 0;
  bool stop_ = false;
};

namespace check_detail
{

template <typename Type, typename Topic>
struct IsOutPort<OutPort<Type, Topic>> : std::true_type
{};

template <typename Type, typename Topic>
struct IsStreamPort<OutPort<Type, Topic>> : std::true_type
{};

}  // namespace check_detail
}  // namespace tact

#endif  // TACT_PORT_OUT_PORT_HPP
