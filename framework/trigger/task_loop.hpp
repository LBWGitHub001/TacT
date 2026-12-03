#ifndef REFACTOR_FRAMEWORK_TRIGGER_TASK_LOOP_HPP
#define REFACTOR_FRAMEWORK_TRIGGER_TASK_LOOP_HPP

#include <atomic>
#include <thread>

namespace refactor
{

/// Input / Signal 模块的潜在线程：idle wait → busy run，直到 request_stop。
///
/// SelfTrigger 不要用本类型（wait 为空会空转）；相机线程自己 `while (!stop) run()`。
///
/// @tparam Mod 用户 Module
template <typename Mod>
class TaskLoop
{
 public:
  /// @param mod 要跑的模块
  explicit TaskLoop(Mod & mod) : mod_(mod) {}

  TaskLoop(const TaskLoop &) = delete;
  TaskLoop & operator=(const TaskLoop &) = delete;

  ~TaskLoop()
  {
    request_stop();
    join();
  }

  /// 启动内核线程。
  void start()
  {
    th_ = std::thread([this] {
      while (!stop_.load()) {
        mod_.wait();
        if (stop_.load()) {
          break;
        }
        mod_.run();
      }
    });
  }

  /// 标记停机并叫醒 wait。
  void request_stop()
  {
    stop_.store(true);
    mod_.request_stop();
  }

  /// 等待线程结束。未 start 则立即返回。
  void join()
  {
    if (th_.joinable()) {
      th_.join();
    }
  }

 private:
  Mod & mod_;
  std::thread th_;
  std::atomic<bool> stop_{false};
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_TRIGGER_TASK_LOOP_HPP
