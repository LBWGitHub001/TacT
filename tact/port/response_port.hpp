#ifndef TACT_PORT_RESPONSE_PORT_HPP
#define TACT_PORT_RESPONSE_PORT_HPP

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <utility>

#include "tact/core/check/port_traits.hpp"
#include "tact/core/data/data_handle.hpp"
#include "tact/core/data/topic.hpp"
#include "tact/core/port/iport.hpp"
#include "tact/port/port_bank.hpp"

namespace tact
{

template <typename Type, typename Topic>
class TypedRequestPort;

template <typename... Ports>
class enable_port;

/// 可靠输出端实现。公共别名是 `ResponsePort<Type, "Name">`。
///
/// @tparam Type 载荷
/// @tparam Topic 谁连谁
template <typename Type, typename Topic>
class TypedResponsePort : public IPort<Type, Topic>
{
  template <typename T, typename TopicT>
  friend class TypedRequestPort;
  template <typename... Ports>
  friend class enable_port;

 public:
  TypedResponsePort() = default;
  TypedResponsePort(const TypedResponsePort &) = delete;
  TypedResponsePort & operator=(const TypedResponsePort &) = delete;

  ~TypedResponsePort()
  {
    if (bank_ != nullptr) {
      bank_->unregister_out(*this);
      bank_ = nullptr;
    }
  }

  /// 把右值移进槽并等到对端 take。不拷 `Type`。
  /// @param value 载荷
  void deliver(Type && value) { deliver(DataHandle<Type>(std::move(value))); }

  /// 只移交句柄，等到对端 take。
  /// @param handle 已有载荷
  void deliver(DataHandle<Type> handle)
  {
    std::unique_lock<std::mutex> lock(mu_);
    cv_.wait(lock, [&] { return stop_ || taken_ >= generation_; });
    if (stop_) {
      return;
    }
    handle_ = std::move(handle);
    ++generation_;
    cv_.notify_all();
    cv_.wait(lock, [&] { return stop_ || taken_ >= generation_; });
  }

  /// 从左值拷进槽。会拷 `Type`，请改 `std::move` 或 `DataHandle`。
  /// @param value 载荷
  [[deprecated("deliver 拷贝了 T，请 std::move 或送 DataHandle")]]
  void deliver(const Type & value)
  {
    deliver(DataHandle<Type>(Type(value)));
  }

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

  void wait_until(std::uint64_t last)
  {
    std::unique_lock<std::mutex> lock(mu_);
    cv_.wait(lock, [&] { return stop_ || generation_ > last; });
  }

  void stop_wait()
  {
    {
      std::lock_guard<std::mutex> lock(mu_);
      stop_ = true;
    }
    cv_.notify_all();
  }

 private:
  void ack(std::uint64_t gen)
  {
    {
      std::lock_guard<std::mutex> lock(mu_);
      if (gen > taken_) {
        taken_ = gen;
      }
    }
    cv_.notify_all();
  }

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
  std::uint64_t taken_ = 0;
  bool stop_ = false;
};

namespace check_detail
{

template <typename Type, typename Topic>
struct IsOutPort<TypedResponsePort<Type, Topic>> : std::true_type
{};

template <typename Type, typename Topic>
struct IsReliablePort<TypedResponsePort<Type, Topic>> : std::true_type
{};

}  // namespace check_detail

template <typename Type, FixedString Name>
using ResponsePort = TypedResponsePort<Type, Topic<Name>>;

}  // namespace tact

#endif  // TACT_PORT_RESPONSE_PORT_HPP
