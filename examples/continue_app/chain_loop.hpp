#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_CHAIN_LOOP_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_CHAIN_LOOP_HPP

#include <atomic>
#include <thread>

namespace continue_app
{

struct Application;

/// 检测线程：`app.spin()` 不会替接续 Module 开线程，所以这条链要手写。
///
/// ```
/// detector.wait();
/// detector.run();   // send DetToSolve
/// solver.run();     // 同线程，立刻 get
/// aimer.run();      // 同线程，立刻 send Command
/// ```
///
/// 不能再对 detector 用 `TaskLoop` / `spin()`：那样会有另一条线程在 `wait` 之后只跑
/// `detector.run()`，接续就接不上。
class ChainLoop
{
 public:
  /// @param app 装配根
  explicit ChainLoop(Application & app);

  ChainLoop(const ChainLoop &) = delete;
  ChainLoop & operator=(const ChainLoop &) = delete;

  ~ChainLoop();

  /// 启动检测线程。
  void start();

  /// 置停并叫醒 detector 的 wait。
  void request_stop();

  /// 等线程结束。未 start 则立即返回。
  void join();

  /// 已完整跑完的圈数。
  std::atomic<int> chains{0};
  /// 一圈结束时，Aimer 发出的帧号不等于 Detector 处理的帧号的次数。应恒为 0：
  /// 说明本帧指令在检测线程回到 wait() 之前已经发出。
  std::atomic<int> torn{0};

 private:
  Application & app_;
  std::thread th_;
  std::atomic<bool> stop_{false};
};

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_CHAIN_LOOP_HPP
