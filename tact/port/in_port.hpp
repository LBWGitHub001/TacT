#ifndef TACT_PORT_IN_PORT_HPP
#define TACT_PORT_IN_PORT_HPP

#include <condition_variable>
#include <cstdint>
#include <mutex>

#include "tact/core/check/port_traits.hpp"
#include "tact/core/data/data_handle.hpp"
#include "tact/port/out_port.hpp"
#include "tact/port/port_bank.hpp"

namespace tact
{

template <typename... Ports>
class enable_port;

/// 流水线输入端。`get` 只拷句柄，不确认交付。
///
/// @tparam Type 载荷
/// @tparam Topic 谁连谁
template <typename Type, typename Topic>
class InPort : public IPort<Type, Topic>
{
  friend class PortBank;
  template <typename... Ports>
  friend class enable_port;

 public:
  InPort() = default;
  InPort(const InPort &) = delete;
  InPort & operator=(const InPort &) = delete;

  ~InPort()
  {
    if (bank_ != nullptr) {
      bank_->unregister_in(*this);
      bank_ = nullptr;
    }
    out_ = nullptr;
  }

  /// @return 当前载荷；尚未到达或未配对为空
  const Type * get() const { return handle().get(); }

  /// 当前槽的句柄。空则尚未到达或未配对。转发请 `send(handle)`，不要 `send(*get())`。
  /// @return 共享所有权的句柄
  DataHandle<Type> handle() const
  {
    OutPort<Type, Topic> * out = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      out = out_;
    }
    if (out == nullptr) {
      return {};
    }
    last_handle_ = out->handle();
    return last_handle_;
  }

  /// @return 对端 generation；未配对为 0
  std::uint64_t generation() const
  {
    OutPort<Type, Topic> * out = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      out = out_;
    }
    if (out == nullptr) {
      return 0;
    }
    return out->generation();
  }

  template <typename Host>
  void bind(Host & host)
  {
    auto & bank = static_cast<PortBank &>(host);
    bank_ = &bank;
    bank.register_in(*this);
  }

  void attach(OutPort<Type, Topic> * out)
  {
    {
      std::lock_guard<std::mutex> lock(mu_);
      out_ = out;
    }
    cv_.notify_all();
  }

  void wait_until(std::uint64_t last)
  {
    OutPort<Type, Topic> * out = nullptr;
    {
      std::unique_lock<std::mutex> lock(mu_);
      cv_.wait(lock, [&] { return stop_ || out_ != nullptr; });
      if (stop_) {
        return;
      }
      out = out_;
    }
    if (out != nullptr) {
      out->wait_until(last);
    }
  }

  void stop_wait()
  {
    OutPort<Type, Topic> * out = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      stop_ = true;
      out = out_;
    }
    cv_.notify_all();
    if (out != nullptr) {
      out->stop_wait();
    }
  }

 private:
  PortBank * bank_ = nullptr;
  OutPort<Type, Topic> * out_ = nullptr;
  mutable DataHandle<Type> last_handle_;
  mutable std::mutex mu_;
  std::condition_variable cv_;
  bool stop_ = false;
};

namespace check_detail
{

template <typename Type, typename Topic>
struct IsInPort<InPort<Type, Topic>> : std::true_type
{};

template <typename Type, typename Topic>
struct IsStreamPort<InPort<Type, Topic>> : std::true_type
{};

}  // namespace check_detail
}  // namespace tact

#endif  // TACT_PORT_IN_PORT_HPP
