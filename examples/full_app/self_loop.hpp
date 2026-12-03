#ifndef AUTO_AIM_EXAMPLES_FULL_APP_SELF_LOOP_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_SELF_LOOP_HPP

#include <atomic>
#include <chrono>
#include <thread>

namespace full_app
{

/// 自触发 Module 的线程：框架不管 wait，自己 `while (!stop) run()`。
/// 不要用 TaskLoop 跑 SelfTrigger（wait 为空会空转）。
///
/// @tparam Mod 自触发 Module
template <typename Mod>
class SelfLoop
{
 public:
  /// @param mod 要跑的模块
  /// @param period 每圈之后的休眠，模拟设备节拍
  SelfLoop(Mod & mod, std::chrono::microseconds period) : mod_(mod), period_(period) {}

  SelfLoop(const SelfLoop &) = delete;
  SelfLoop & operator=(const SelfLoop &) = delete;

  ~SelfLoop()
  {
    request_stop();
    join();
  }

  void start()
  {
    th_ = std::thread([this] {
      while (!stop_.load()) {
        mod_.run();
        std::this_thread::sleep_for(period_);
      }
    });
  }

  void request_stop() { stop_.store(true); }

  void join()
  {
    if (th_.joinable()) {
      th_.join();
    }
  }

 private:
  Mod & mod_;
  std::chrono::microseconds period_;
  std::thread th_;
  std::atomic<bool> stop_{false};
};

/// 输入触发 Tracker + 紧随其后的接续 Module：同一条线程里
/// `trk.wait(); trk.run(); next.run();`，接续不另开线程。
///
/// @tparam Trk 输入触发 Module
/// @tparam Next 接续 Module
template <typename Trk, typename Next>
class ChainLoop
{
 public:
  ChainLoop(Trk & trk, Next & next) : trk_(trk), next_(next) {}

  ChainLoop(const ChainLoop &) = delete;
  ChainLoop & operator=(const ChainLoop &) = delete;

  ~ChainLoop()
  {
    request_stop();
    join();
  }

  void start()
  {
    th_ = std::thread([this] {
      while (!stop_.load()) {
        trk_.wait();
        if (stop_.load()) {
          break;
        }
        trk_.run();
        next_.run();
      }
    });
  }

  void request_stop()
  {
    stop_.store(true);
    trk_.request_stop();
  }

  void join()
  {
    if (th_.joinable()) {
      th_.join();
    }
  }

 private:
  Trk & trk_;
  Next & next_;
  std::thread th_;
  std::atomic<bool> stop_{false};
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_SELF_LOOP_HPP
