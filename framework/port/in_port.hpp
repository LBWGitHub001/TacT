#ifndef REFACTOR_FRAMEWORK_PORT_IN_PORT_HPP
#define REFACTOR_FRAMEWORK_PORT_IN_PORT_HPP

#include <condition_variable>
#include <cstdint>
#include <mutex>

#include "framework/data/data_handle.hpp"
#include "framework/port/out_port.hpp"
#include "framework/port/port_bank.hpp"

namespace refactor
{

template <typename... Ports>
class enable_port;

/// 直连输入端。同一 Application、同一 Topic 只能有一个 InPort。
///
/// 构造时不接线；`bind(PortBank &)` 由 Module 在 `parent_` 就绪后调用。
/// 未配对时 `wait_until` 阻塞到 `attach` 或 `stop_wait`，避免 TaskLoop 空转。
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

  /// 从本实例的接线表注销。
  ~InPort()
  {
    if (bank_ != nullptr) {
      bank_->unregister_in(*this);
      bank_ = nullptr;
    }
    out_ = nullptr;
  }

  /// @return 当前载荷；尚未到达或未配对为空
  const Type * get() const
  {
    OutPort<Type, Topic> * out = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      out = out_;
    }
    if (out == nullptr) {
      return nullptr;
    }
    last_handle_ = out->handle();
    return last_handle_.get();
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

 protected:
  /// 登记到 Application 的 PortBank。两端齐了就 attach。
  ///
  /// `enable_port::install_ports` 在 Module 构造里调用。
  ///
  /// @param bank 本 Application 的接线表
  /// @throws std::logic_error 该 App 上 Topic 已有另一个 In，或 Type 不一致
  void bind(PortBank & bank)
  {
    bank_ = &bank;
    bank.register_in(*this);
  }

  /// 由 PortBank 在配对或注销时调用。
  ///
  /// 未配对的 `wait_until` 等在本端 cv 上；attach 后必须 notify，否则会一直睡。
  ///
  /// @param out 对端；空指针表示断开
  void attach(OutPort<Type, Topic> * out)
  {
    {
      std::lock_guard<std::mutex> lock(mu_);
      out_ = out;
    }
    cv_.notify_all();
  }

  /// 等到对端 generation > last。未配对则等到 attach 或 stop_wait。
  ///
  /// 先在本端等齐对端，再转入 OutPort 门铃；两把锁不嵌套，避免和 send 死锁。
  ///
  /// @param last 上次见到的代数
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

  /// 叫醒未配对等待，并转给对端 OutPort。不与 Module 的 request_stop 同名。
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

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PORT_IN_PORT_HPP
