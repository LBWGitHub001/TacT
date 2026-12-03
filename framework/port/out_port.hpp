#ifndef REFACTOR_FRAMEWORK_PORT_OUT_PORT_HPP
#define REFACTOR_FRAMEWORK_PORT_OUT_PORT_HPP

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <utility>

#include "framework/data/data_handle.hpp"
#include "framework/port/iport.hpp"
#include "framework/port/port_bank.hpp"

namespace refactor
{

template <typename Type, typename Topic>
class InPort;

template <typename... Ports>
class enable_port;

/// 直连输出端。持有当前槽。同一 Application、同一 Topic 只能有一个 OutPort。
///
/// 构造时不接线；`bind(PortBank &)` 由 Module 在 `parent_` 就绪后调用。
/// 析构走事先记下的 bank 指针，不能再沿 `parent()`（成员先于基类销毁）。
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

 protected:
  /// 登记到 Application 的 PortBank。两端齐了就 attach。
  ///
  /// `enable_port::install_ports` 在 Module 构造里调用。
  ///
  /// @param bank 本 Application 的接线表
  /// @throws std::logic_error 该 App 上 Topic 已有另一个 Out，或 Type 不一致
  void bind(PortBank & bank)
  {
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

  /// 唤醒正在 wait_until 的线程，供停机。不与 Module 的 request_stop 同名。
  void stop_wait()
  {
    {
      std::lock_guard<std::mutex> lock(mu_);
      stop_ = true;
    }
    cv_.notify_all();
  }

 private:
  /// @return 当前句柄副本；尚未 send 过为空
  DataHandle<Type> handle() const
  {
    std::lock_guard<std::mutex> lock(mu_);
    return handle_;
  }

  /// @return 门铃代数；从未 send 为 0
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

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PORT_OUT_PORT_HPP
