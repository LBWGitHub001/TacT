#include <atomic>
#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "application.hpp"
#include "chain_loop.hpp"
#include "gtest/gtest.h"

namespace
{

using continue_app::Application;
using continue_app::ChainLoop;

bool wait_for(const std::function<bool()> & cond, std::chrono::milliseconds timeout)
{
  const auto deadline = std::chrono::steady_clock::now() + timeout;
  while (std::chrono::steady_clock::now() < deadline) {
    if (cond()) {
      return true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  return cond();
}

int count_of(const std::string & text, const std::string & needle)
{
  int n = 0;
  for (std::size_t pos = text.find(needle); pos != std::string::npos;
       pos = text.find(needle, pos + needle.size())) {
    ++n;
  }
  return n;
}

TEST(ContinueApp, SpinOnceRunsWholeChain)
{
  Application app;
  for (int i = 0; i < 5; ++i) {
    app.spin_once();
  }

  // 接续不用门铃：同一拍里 detector → solver → aimer → sink 顺着跑完
  EXPECT_EQ(app.detector.runs.load(), 5);
  EXPECT_EQ(app.solver.runs.load(), 5);
  EXPECT_EQ(app.aimer.runs.load(), 5);
  EXPECT_EQ(app.sink.sent.load(), 5);
  EXPECT_EQ(app.solver.imu_hits.load(), 5);
  EXPECT_EQ(app.solver.imu_misses.load(), 0);

  const auto log = app.sink.sent_log();
  ASSERT_EQ(log.size(), 5u);
  for (int i = 0; i < 5; ++i) {
    // 本帧指令：帧号逐拍对上
    EXPECT_EQ(log[i].frame_id, i);
    EXPECT_TRUE(log[i].control);
    // 世界系 = 云台姿态 0.1 + 装甲板 0.2；pitch 再加弹道 0.01 * 距离 3
    EXPECT_NEAR(log[i].yaw, 0.3, 1e-9);
    EXPECT_NEAR(log[i].pitch, 0.13, 1e-9);
    EXPECT_EQ(log[i].seq, i + 1);
  }
}

TEST(ContinueApp, NoArmorGivesNoControl)
{
  Application app;
  app.camera.armor_visible = false;
  app.spin_once();
  app.spin_once();

  const auto log = app.sink.sent_log();
  ASSERT_EQ(log.size(), 2u);
  EXPECT_FALSE(log[0].control);
  EXPECT_FALSE(log[1].control);
  EXPECT_DOUBLE_EQ(log[1].yaw, 0.0);
}

TEST(ContinueApp, ContinuationIsIdleWithoutUpstream)
{
  Application app;
  // 没有任何上游 run：接续自己什么也不会做，也没有线程会替它等
  app.solver.run();
  app.aimer.run();
  EXPECT_EQ(app.solver.runs.load(), 0);
  EXPECT_EQ(app.aimer.runs.load(), 0);
  EXPECT_EQ(app.sink.sent.load(), 0);
}

TEST(ContinueApp, StructInfoMarksContinuation)
{
  Application app;
  const std::string info = app.struct_info();
  EXPECT_EQ(count_of(info, "[ContinuationTrigger]"), 2);
  EXPECT_NE(info.find("continue_app::SolverModule [ContinuationTrigger]"), std::string::npos);
  EXPECT_NE(info.find("continue_app::AimerModule [ContinuationTrigger]"), std::string::npos);
  EXPECT_NE(info.find("continue_app::DetectorModule [InputTrigger]"), std::string::npos);
  EXPECT_NE(
    info.find("continue_app::DetToSolve: continue_app::DetectorModule -> continue_app::SolverModule"),
    std::string::npos);
  EXPECT_NE(
    info.find("continue_app::SolveToAim: continue_app::SolverModule -> continue_app::AimerModule"),
    std::string::npos);

  const std::string view = app.struct_for_view();
  EXPECT_EQ(count_of(view, "\"trigger\": \"ContinuationTrigger\""), 2);
}

TEST(ContinueApp, AppSpinDoesNotRunContinuation)
{
  using namespace std::chrono_literals;
  Application app;
  std::atomic<bool> spin_returned{false};
  std::thread spinner([&] {
    app.spin();
    spin_returned.store(true);
  });

  // spin 只给相机 / 检测 / 串口各开一条线程；接续不占线程，也不会被谁顺手带上
  ASSERT_TRUE(wait_for([&] { return app.detector.runs.load() >= 5; }, 10s));
  app.request_stop();
  EXPECT_TRUE(wait_for([&] { return spin_returned.load(); }, 10s));
  spinner.join();

  EXPECT_GE(app.detector.runs.load(), 5);
  EXPECT_EQ(app.solver.runs.load(), 0);
  EXPECT_EQ(app.aimer.runs.load(), 0);
  EXPECT_EQ(app.sink.sent.load(), 0);
}

TEST(ContinueApp, ChainLoopRunsContinuationOnDetectorThread)
{
  using namespace std::chrono_literals;
  Application app;
  ChainLoop chain(app);
  std::thread camera([&] { app.camera.spin(); });
  std::thread uart([&] { app.sink.spin(); });
  chain.start();

  ASSERT_TRUE(wait_for([&] { return app.sink.sent.load() >= 20; }, 10s));

  app.camera.request_stop();
  chain.request_stop();
  app.sink.request_stop();
  camera.join();
  chain.join();
  uart.join();

  // 三个 run 同一条线程，不是串口那条
  const auto det = app.detector.thread_tag.load();
  EXPECT_NE(det, 0u);
  EXPECT_EQ(app.solver.thread_tag.load(), det);
  EXPECT_EQ(app.aimer.thread_tag.load(), det);
  EXPECT_NE(app.sink.thread_tag.load(), det);

  // 嵌套 busy：Aimer 每次 run 时检测线程那一圈都还没结束
  EXPECT_GT(app.aimer.runs.load(), 0);
  EXPECT_EQ(app.aimer.nested_runs.load(), app.aimer.runs.load());
  EXPECT_EQ(app.chain_in_flight.load(), 0);

  // 本帧指令在检测线程回到 wait 之前已经发出，没有错位
  EXPECT_GT(chain.chains.load(), 0);
  EXPECT_EQ(chain.torn.load(), 0);
  // 三者逐帧同步：解算和瞄准的次数等于检测次数
  EXPECT_EQ(app.solver.runs.load(), app.detector.runs.load());
  EXPECT_EQ(app.aimer.runs.load(), app.detector.runs.load());
  EXPECT_EQ(app.solver.imu_misses.load(), 0);

  // 串口那边收到的帧号严格递增
  const auto log = app.sink.sent_log();
  ASSERT_FALSE(log.empty());
  for (std::size_t i = 1; i < log.size(); ++i) {
    EXPECT_GT(log[i].frame_id, log[i - 1].frame_id);
    EXPECT_TRUE(log[i].control);
  }
}

TEST(ContinueApp, ChainLoopStopsWhileCameraRunning)
{
  using namespace std::chrono_literals;
  Application app;
  ChainLoop chain(app);
  std::thread camera([&] { app.camera.spin(); });
  chain.start();
  ASSERT_TRUE(wait_for([&] { return chain.chains.load() >= 5; }, 10s));

  // 相机还在出帧时停：链线程必须从 wait 里被叫醒，不死锁
  chain.request_stop();
  chain.join();
  app.camera.request_stop();
  camera.join();
  EXPECT_EQ(chain.torn.load(), 0);
}

}  // namespace
