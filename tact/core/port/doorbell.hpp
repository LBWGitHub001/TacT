#ifndef TACT_CORE_PORT_DOORBELL_HPP
#define TACT_CORE_PORT_DOORBELL_HPP

#include <condition_variable>
#include <cstdint>
#include <mutex>

namespace tact
{

/// 多输入触发器共享门铃。多个 OutPort / ResponsePort 可指向同一门铃实例。
/// 只依赖标准库，不涉及具体端口或组件类型。
class Doorbell
{
 public:
  Doorbell() = default;
  Doorbell(const Doorbell &) = delete;
  Doorbell & operator=(const Doorbell &) = delete;

  void ring()
  {
    {
      std::lock_guard<std::mutex> lock(mu_);
      ++seq_;
    }
    cv_.notify_all();
  }

  void stop()
  {
    {
      std::lock_guard<std::mutex> lock(mu_);
      stop_ = true;
    }
    cv_.notify_all();
  }

  std::uint64_t sequence() const
  {
    std::lock_guard<std::mutex> lock(mu_);
    return seq_;
  }

  void wait(std::uint64_t last_seq)
  {
    std::unique_lock<std::mutex> lock(mu_);
    cv_.wait(lock, [&] { return stop_ || seq_ != last_seq; });
  }

 private:
  mutable std::mutex mu_;
  std::condition_variable cv_;
  std::uint64_t seq_ = 0;
  bool stop_ = false;
};

}  // namespace tact

#endif  // TACT_CORE_PORT_DOORBELL_HPP
