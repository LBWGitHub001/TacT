#include <atomic>
#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <tuple>
#include <type_traits>
#include <vector>

#include "application.hpp"
#include "gtest/gtest.h"

namespace
{

using fanout_app::Application;
using fanout_app::TrackState;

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

std::vector<int> iota_ids(int n)
{
  std::vector<int> ids;
  for (int i = 0; i < n; ++i) {
    ids.push_back(i);
  }
  return ids;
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

// 三个出口 Type 相同、Topic 不同：框架允许，一对多就是多个 Topic。
using TrackerPorts = fanout_app::TrackerModule::PortsTuple;
static_assert(std::tuple_size_v<TrackerPorts> == 4, "一个 In 加三个 Out");
static_assert(std::is_same_v<std::tuple_element_t<1, TrackerPorts>,
                             tact::OutPort<fanout_app::TargetFrame, tact::Topic<"TrackedTarget">>>);
static_assert(
    std::is_same_v<std::tuple_element_t<2, TrackerPorts>,
                   tact::OutPort<fanout_app::TargetFrame, tact::Topic<"TelemetryTarget">>>);
static_assert(std::is_same_v<std::tuple_element_t<3, TrackerPorts>,
                             tact::OutPort<fanout_app::TargetFrame, tact::Topic<"DebugTarget">>>);

TEST(FanoutApp, SameFrameReachesAllThreeBranches)
{
  Application app;
  app.init();
  for (int i = 0; i < 10; ++i) {
    app.spin_once();
  }

  const std::vector<int> expect = iota_ids(10);
  EXPECT_EQ(app.tracker.sent_ids.snapshot(), expect);
  EXPECT_EQ(app.planner.frame_ids.snapshot(), expect);
  EXPECT_EQ(app.info.frame_ids.snapshot(), expect);
  EXPECT_EQ(app.debug.frame_ids.snapshot(), expect);

  EXPECT_EQ(app.tracker.runs.load(), 10);
  EXPECT_EQ(app.info.last_frame.load(), 9);
  EXPECT_EQ(app.debug.last_frame.load(), 9);
  EXPECT_EQ(app.sink.sent.load(), 10);
  EXPECT_EQ(app.sink.sent_log().back().frame_id, 9);
  // 原图全部能按帧号从 GlobalBus 取回
  EXPECT_EQ(app.debug.image_hits.load(), 10);
  EXPECT_EQ(app.debug.image_misses.load(), 0);
  EXPECT_EQ(app.debug.skipped.load(), 0);
}

TEST(FanoutApp, TopologyShowsFanOutFromTracker)
{
  Application app;
  app.init();
  const std::string info = app.struct_info();
  EXPECT_EQ(count_of(info, "Out tact::Topic<\"TrackedTarget\">"), 1);
  EXPECT_EQ(count_of(info, "Out tact::Topic<\"TelemetryTarget\">"), 1);
  EXPECT_EQ(count_of(info, "Out tact::Topic<\"DebugTarget\">"), 1);
  EXPECT_NE(
      info.find(
          "tact::Topic<\"TrackedTarget\">: fanout_app::TrackerModule -> fanout_app::PlannerModule"),
      std::string::npos);
  EXPECT_NE(info.find("tact::Topic<\"TelemetryTarget\">: fanout_app::TrackerModule -> "
                      "fanout_app::InfoPublisherModule"),
            std::string::npos);
  EXPECT_NE(
      info.find(
          "tact::Topic<\"DebugTarget\">: fanout_app::TrackerModule -> fanout_app::DebugPlotModule"),
      std::string::npos);

  // Tracker 是第 3 个子 Module（id 0.2），links 里它有三条 Port 出边
  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"name\": \"fanout_app::TrackerModule\""), std::string::npos);
  EXPECT_EQ(count_of(view, "\"from\": \"0.2\""), 3);
  EXPECT_NE(view.find("\"from\": \"0.2\", \"to\": \"0.3\""), std::string::npos);
  EXPECT_NE(view.find("\"from\": \"0.2\", \"to\": \"0.5\""), std::string::npos);
  EXPECT_NE(view.find("\"from\": \"0.2\", \"to\": \"0.6\""), std::string::npos);
  EXPECT_NE(view.find("ImageHistory"), std::string::npos);
  EXPECT_NE(view.find("TrackerState"), std::string::npos);
  EXPECT_NE(view.find("\"kind\": \"bus\""), std::string::npos);
}

TEST(FanoutApp, BranchesAgreeOnTrackerState)
{
  Application app;
  app.init();
  const std::vector<int> armors = {0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1};

  bool saw_lost = false;
  bool saw_detecting = false;
  bool saw_tracking = false;
  bool saw_temp_lost = false;
  for (std::size_t i = 0; i < armors.size(); ++i) {
    app.camera.scene_armors = armors[i];
    app.spin_once();

    const TrackState state = app.tracker.state();
    const bool valid = state == TrackState::Tracking || state == TrackState::TempLost;
    const auto log = app.sink.sent_log();
    ASSERT_EQ(log.size(), i + 1);

    // 三路对同一帧、同一个状态机结果看法一致
    EXPECT_EQ(app.info.last_frame.load(), static_cast<int>(i));
    EXPECT_EQ(app.debug.last_frame.load(), static_cast<int>(i));
    EXPECT_EQ(log.back().frame_id, static_cast<int>(i));
    EXPECT_EQ(app.info.last_valid.load(), valid) << "beat " << i;
    EXPECT_EQ(log.back().control, valid) << "beat " << i;
    EXPECT_EQ(app.debug.last_state.load(), static_cast<int>(state)) << "beat " << i;

    saw_lost |= state == TrackState::Lost;
    saw_detecting |= state == TrackState::Detecting;
    saw_tracking |= state == TrackState::Tracking;
    saw_temp_lost |= state == TrackState::TempLost;
  }
  EXPECT_TRUE(saw_lost);
  EXPECT_TRUE(saw_detecting);
  EXPECT_TRUE(saw_tracking);
  EXPECT_TRUE(saw_temp_lost);

  // 最后一帧重新见到装甲板：Detecting，不控制
  EXPECT_EQ(app.tracker.state(), TrackState::Detecting);
  EXPECT_FALSE(app.sink.sent_log().back().control);
}

TEST(FanoutApp, TrackingCommandCarriesTarget)
{
  Application app;
  app.init();
  for (int i = 0; i < 4; ++i) {
    app.spin_once();
  }
  ASSERT_EQ(app.tracker.state(), TrackState::Tracking);
  const auto log = app.sink.sent_log();
  EXPECT_FALSE(log[0].control);
  EXPECT_FALSE(log[1].control);
  EXPECT_TRUE(log[2].control);
  EXPECT_TRUE(log[3].control);
  EXPECT_DOUBLE_EQ(log[3].yaw, 0.2);
  EXPECT_DOUBLE_EQ(log[3].pitch, 0.1);
  // seq 单调递增
  for (std::size_t i = 1; i < log.size(); ++i) {
    EXPECT_GT(log[i].seq, log[i - 1].seq);
  }
}

TEST(FanoutApp, PlannerPollsLatestWhenCameraPaused)
{
  Application app;
  app.init();
  for (int i = 0; i < 4; ++i) {
    app.spin_once();
  }
  const int tracker_runs = app.tracker.runs.load();
  const int info_published = app.info.published.load();
  const int plotted = app.debug.plotted.load();
  ASSERT_EQ(app.planner.stale_replans.load(), 0);

  // 相机暂停：没有新帧。Planner 是 Timer 周期轮询，仍会重复规划最后一个目标
  app.camera.enabled = false;
  for (int i = 0; i < 5; ++i) {
    app.spin_once();
  }

  EXPECT_EQ(app.tracker.runs.load(), tracker_runs);
  EXPECT_EQ(app.info.published.load(), info_published);
  EXPECT_EQ(app.debug.plotted.load(), plotted);
  EXPECT_EQ(app.planner.stale_replans.load(), 5);
  EXPECT_EQ(app.planner.planned.load(), 9);
  EXPECT_EQ(app.sink.sent.load(), 9);
  EXPECT_EQ(app.planner.frame_ids.snapshot(), iota_ids(4));
  EXPECT_EQ(app.sink.sent_log().back().frame_id, 3);
}

TEST(FanoutApp, SlowDebugBranchDoesNotBlockMainChain)
{
  using namespace std::chrono_literals;
  Application app;
  app.init();
  app.debug.cost_ms = 20;

  std::atomic<bool> spin_returned{false};
  std::thread spinner([&] {
    app.spin();
    spin_returned.store(true);
  });

  const bool ran = wait_for(
    [&] { return app.debug.plotted.load() >= 5 && app.tracker.runs.load() >= 60; }, 20s);
  app.request_stop();
  EXPECT_TRUE(wait_for([&] { return spin_returned.load(); }, 10s));
  spinner.join();
  ASSERT_TRUE(ran);

  const int frames = app.camera.next_id.load();
  const int tracked = app.tracker.runs.load();
  const auto tracker_ids = app.tracker.sent_ids.snapshot();
  const auto debug_ids = app.debug.frame_ids.snapshot();
  ASSERT_FALSE(debug_ids.empty());

  // 主链追得上相机；快分支（目标信息、指令）跟着走
  EXPECT_GE(frames, tracked);
  EXPECT_GE(tracked, 60);
  EXPECT_GT(app.info.published.load(), app.debug.plotted.load());
  EXPECT_GT(app.sink.sent.load(), 0);
  EXPECT_GT(app.planner.runs.load(), 0);

  // 慢分支被覆盖：处理的帧少于总帧数，帧号跳号，但严格递增、不超过 Tracker 的最后一帧
  EXPECT_LT(app.debug.plotted.load(), tracked);
  EXPECT_GT(app.debug.skipped.load(), 0);
  for (std::size_t i = 1; i < debug_ids.size(); ++i) {
    EXPECT_GT(debug_ids[i], debug_ids[i - 1]);
  }
  EXPECT_LE(debug_ids.back(), tracker_ids.back());
  // 看到的加漏掉的 = 首尾帧号之间的全部帧
  EXPECT_EQ(
    app.debug.plotted.load() + app.debug.skipped.load(), debug_ids.back() - debug_ids.front() + 1);
}

TEST(FanoutApp, SpinStopsWithBranchesBusy)
{
  using namespace std::chrono_literals;
  Application app;
  app.init();
  app.debug.cost_ms = 20;

  std::atomic<bool> spin_returned{false};
  std::thread spinner([&] {
    app.spin();
    spin_returned.store(true);
  });
  ASSERT_TRUE(wait_for([&] { return app.debug.plotted.load() >= 1; }, 10s));

  // 慢分支正在跑时停机，spin 必须在有限时间内返回
  app.request_stop();
  EXPECT_TRUE(wait_for([&] { return spin_returned.load(); }, 10s));
  spinner.join();
}

}  // namespace
