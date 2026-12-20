#include <atomic>
#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "application.hpp"
#include "gtest/gtest.h"

namespace
{

using continue_app::Application;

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
  app.init();
  for (int i = 0; i < 5; ++i) {
    app.spin_once();
  }

  EXPECT_EQ(app.detector.runs.load(), 5);
  EXPECT_EQ(app.detector.solver.runs.load(), 5);
  EXPECT_EQ(app.detector.aimer.runs.load(), 5);
  EXPECT_EQ(app.sink.sent.load(), 5);
  EXPECT_EQ(app.detector.solver.imu_hits.load(), 5);
  EXPECT_EQ(app.detector.solver.imu_misses.load(), 0);

  const auto log = app.sink.sent_log();
  ASSERT_EQ(log.size(), 5u);
  for (int i = 0; i < 5; ++i) {
    EXPECT_EQ(log[i].frame_id, i);
    EXPECT_TRUE(log[i].control);
    EXPECT_NEAR(log[i].yaw, 0.3, 1e-9);
    EXPECT_NEAR(log[i].pitch, 0.13, 1e-9);
    EXPECT_EQ(log[i].seq, i + 1);
  }
}

TEST(ContinueApp, NoArmorGivesNoControl)
{
  Application app;
  app.init();
  app.camera.armor_visible = false;
  app.spin_once();
  app.spin_once();

  const auto log = app.sink.sent_log();
  ASSERT_EQ(log.size(), 2u);
  EXPECT_FALSE(log[0].control);
  EXPECT_FALSE(log[1].control);
  EXPECT_DOUBLE_EQ(log[1].yaw, 0.0);
}

TEST(ContinueApp, StructInfoMarksProcess)
{
  Application app;
  app.init();
  const std::string info = app.struct_info();
  EXPECT_EQ(count_of(info, "[ContinuationTrigger]"), 0);
  EXPECT_NE(info.find("continue_app::DetectorModule [InputTrigger]"), std::string::npos);
  EXPECT_NE(info.find("continue_app::SolverProcess"), std::string::npos);
  EXPECT_NE(info.find("continue_app::AimerProcess"), std::string::npos);
  EXPECT_EQ(info.find("continue_app::DetToSolve"), std::string::npos);
  EXPECT_EQ(info.find("continue_app::SolveToAim"), std::string::npos);
  EXPECT_NE(
      info.find(
          "tact::Topic<\"RawImage\">: continue_app::CameraModule -> continue_app::DetectorModule"),
      std::string::npos);
  EXPECT_NE(info.find("tact::Topic<\"AimCommand\">: continue_app::DetectorModule -> "
                      "continue_app::UartSinkModule"),
            std::string::npos);

  const std::string view = app.struct_for_view();
  EXPECT_EQ(count_of(view, "\"trigger\": \"ContinuationTrigger\""), 0);
  EXPECT_GE(count_of(view, "\"layer\": \"Process\""), 2);
  EXPECT_NE(view.find("continue_app::SolverProcess"), std::string::npos);
  EXPECT_NE(view.find("continue_app::AimerProcess"), std::string::npos);
}

TEST(ContinueApp, AppSpinRunsProcessesOnDetectorThread)
{
  using namespace std::chrono_literals;
  Application app;
  app.init();
  std::atomic<bool> spin_returned{false};
  std::thread spinner([&] {
    app.spin();
    spin_returned.store(true);
  });

  ASSERT_TRUE(wait_for([&] { return app.sink.sent.load() >= 20; }, 10s));
  app.request_stop();
  EXPECT_TRUE(wait_for([&] { return spin_returned.load(); }, 10s));
  spinner.join();

  EXPECT_GE(app.detector.runs.load(), 20);
  EXPECT_EQ(app.detector.solver.runs.load(), app.detector.runs.load());
  EXPECT_EQ(app.detector.aimer.runs.load(), app.detector.runs.load());
  EXPECT_EQ(app.detector.solver.imu_misses.load(), 0);

  const auto det = app.detector.thread_tag.load();
  EXPECT_NE(det, 0u);
  EXPECT_EQ(app.detector.solver.thread_tag.load(), det);
  EXPECT_EQ(app.detector.aimer.thread_tag.load(), det);
  EXPECT_NE(app.sink.thread_tag.load(), det);

  const auto log = app.sink.sent_log();
  ASSERT_FALSE(log.empty());
  for (std::size_t i = 1; i < log.size(); ++i) {
    EXPECT_GT(log[i].frame_id, log[i - 1].frame_id);
    EXPECT_TRUE(log[i].control);
  }
}

TEST(ContinueApp, AppSpinStopsWhileCameraRunning)
{
  using namespace std::chrono_literals;
  Application app;
  app.init();
  std::atomic<bool> spin_returned{false};
  std::thread spinner([&] {
    app.spin();
    spin_returned.store(true);
  });
  ASSERT_TRUE(wait_for([&] { return app.detector.runs.load() >= 5; }, 10s));

  app.request_stop();
  EXPECT_TRUE(wait_for([&] { return spin_returned.load(); }, 10s));
  spinner.join();
  EXPECT_GE(app.detector.solver.runs.load(), 5);
}

}  // namespace
