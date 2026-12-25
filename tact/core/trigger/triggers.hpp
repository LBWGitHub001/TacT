#ifndef TACT_CORE_TRIGGER_TRIGGERS_HPP
#define TACT_CORE_TRIGGER_TRIGGERS_HPP

#include <atomic>
#include <condition_variable>
#include <mutex>

namespace tact
{

/// 输入门铃 Trigger。core 只声明，`tact/trigger/input_trigger.hpp` 补定义。
template <typename Topic>
struct input_trigger_impl;

/// Server 默认 Trigger。`input_trigger_impl` 的别名。
template <typename Topic>
using server_trigger_impl = input_trigger_impl<Topic>;

/// 触发设计基类。热路径无虚函数。wait / request_stop 在组件上。
class ITrigger
{
 public:
  /// 自触发：立即返回。输入 / 信号在派生类里阻塞。
  void wait() {}

  /// 停机：派生类可覆盖以叫醒 wait。
  void request_stop() { stop_.store(true); }

  /// @return 是否已 request_stop
  bool stopped() const { return stop_.load(); }

 protected:
  std::atomic<bool> stop_{false};
};

/// 自触发。框架不管 wait；相机/串口自己循环。
class SelfTrigger : public ITrigger
{};

/// 信号触发。notify 在 Module 上（继承而来），可跨线程叫醒 wait。
class SignalTrigger : public ITrigger
{
 public:
  /// 阻塞到 notify 或 request_stop。
  void wait()
  {
    std::unique_lock<std::mutex> lock(mu_);
    cv_.wait(lock, [&] { return stop_.load() || pending_; });
    pending_ = false;
  }

  /// 叫醒一次 wait。不带载荷。
  void notify()
  {
    {
      std::lock_guard<std::mutex> lock(mu_);
      pending_ = true;
      notified_ = true;
    }
    cv_.notify_all();
  }

  /// 叫醒正在 wait 的线程。
  void request_stop()
  {
    {
      // 与 wait 共用互斥量，避免在检查谓词和进入等待之间丢失通知。
      std::lock_guard<std::mutex> lock(mu_);
      ITrigger::request_stop();
    }
    cv_.notify_all();
  }

  /// @return 是否发生过 notify；测试用
  bool notified() const
  {
    std::lock_guard<std::mutex> lock(mu_);
    return notified_;
  }

 private:
  mutable std::mutex mu_;
  std::condition_variable cv_;
  bool pending_ = false;
  bool notified_ = false;
};

/// 公共信号触发别名。
using Signal = SignalTrigger;

}  // namespace tact

#endif  // TACT_CORE_TRIGGER_TRIGGERS_HPP
