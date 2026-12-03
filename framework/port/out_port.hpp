#ifndef REFACTOR_FRAMEWORK_PORT_OUT_PORT_HPP
#define REFACTOR_FRAMEWORK_PORT_OUT_PORT_HPP

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <utility>

#include "framework/data/data_handle.hpp"
#include "framework/port/iport.hpp"
#include "framework/port/port_binding.hpp"

namespace refactor
{

template <typename Type, typename Topic>
class InPort;

/// 直连输出端。持有当前槽。同一 Topic 只能有一个 OutPort。
///
/// @tparam Type 载荷
/// @tparam Topic 谁连谁
template <typename Type, typename Topic>
class OutPort : public IPort<Type, Topic>
{
 public:
  /// 登记为该 Topic 唯一 Out。若已有 Out 则抛错（一对多不允许）。
  /// 若 In 已存在，立刻把 In 接到本槽。
  /// @throws std::logic_error Topic 上已有 OutPort
  OutPort();

  OutPort(const OutPort &) = delete;
  OutPort & operator=(const OutPort &) = delete;

  ~OutPort();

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
  mutable std::mutex mu_;
  std::condition_variable cv_;
  DataHandle<Type> handle_;
  std::uint64_t generation_ = 0;
  bool stop_ = false;
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PORT_OUT_PORT_HPP
