#include <atomic>
#include <chrono>
#include <cmath>
#include <functional>
#include <thread>

#include "application.hpp"
#include "framework/data/timestamp.hpp"
#include "framework/trigger/task_loop.hpp"
#include "gtest/gtest.h"
#include "pump.hpp"
#include "self_loop.hpp"

namespace
{

using full_app::Application;
using full_app::BuffState;
using full_app::CmdSource;
using full_app::Command;
using full_app::GimbalPose;
using full_app::Mode;
using full_app::TrackState;

/// 同步测试台：单线程，用 SyncPump 按 InputTrigger 语义推进。
struct Rig
{
  Application app;
  full_app::SyncPump<Application> pump{app};

  /// 一帧：下位机先发该帧时间戳的 IMU（相机无时钟，时间戳 = 帧号），再走一拍。
  void step(int armors, bool rune = false, bool imu = true, double pose_yaw = 0.1)
  {
    app.hik.scene_armors = armors;
    app.hik.scene_rune = rune;
    if (imu) {
      app.uart.inject_gimbal(app.hik.next_id.load(), GimbalPose{pose_yaw, 0.0, 0.0, 25.0});
    }
    pump.step();
  }

  void steps(int n, int armors, bool rune = false)
  {
    for (int i = 0; i < n; ++i) {
      step(armors, rune);
    }
  }

  TrackState aim_state() const
  {
    const auto * s = app.aim_tracker.fsm.get();
    return s == nullptr ? TrackState::Lost : s->state;
  }

  BuffState buff_state() const
  {
    const auto * s = app.buff_tracker.fsm.get();
    return s == nullptr ? BuffState::Lose : s->state;
  }
};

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

TEST(FullApp, SwitchToAim)
{
  Rig r;
  r.app.uart.inject_mode(Mode::AutoAim);
  r.steps(4, 1);

  // 只有自瞄一路收到帧
  EXPECT_EQ(r.app.camera_switch.to_aim.load(), 4);
  EXPECT_EQ(r.app.camera_switch.to_buff.load(), 0);
  EXPECT_EQ(r.app.camera_switch.to_client.load(), 0);
  EXPECT_EQ(r.app.aim_detector.runs.load(), 4);
  EXPECT_EQ(r.app.buff_detector.runs.load(), 0);
  EXPECT_EQ(r.app.client.frames.load(), 0);
  EXPECT_EQ(r.app.buff_tracker.runs.load(), 0);

  // Detecting 两拍、Tracking 两拍
  EXPECT_EQ(r.aim_state(), TrackState::Tracking);
  EXPECT_EQ(r.app.aim_tracker.runs.load(), 4);
  EXPECT_EQ(r.app.aim_tracker.imu_hits.load(), 4);
  EXPECT_EQ(r.app.aim_tracker.imu_misses.load(), 0);

  // 接续：每个 Tracker 拍后紧跟一次 gimbal.run()，UART 发出 4 条指令
  const auto log = r.app.uart.sent_log();
  ASSERT_EQ(log.size(), 4u);
  EXPECT_FALSE(log[0].control);
  EXPECT_FALSE(log[1].control);
  EXPECT_TRUE(log[2].control);
  EXPECT_TRUE(log[2].shoot);
  EXPECT_EQ(log[3].source, CmdSource::Aim);
  EXPECT_TRUE(log[3].control);
  EXPECT_TRUE(log[3].shoot);
  // 世界系 = 云台姿态 0.1 + 装甲板相对角 0.2
  EXPECT_NEAR(log[3].yaw, 0.3, 1e-9);
  EXPECT_NEAR(log[3].pitch, 0.1, 1e-9);
  EXPECT_EQ(r.app.gimbal.aim_cmds.load(), 4);
  EXPECT_EQ(r.app.gimbal.buff_cmds.load(), 0);
}

TEST(FullApp, SwitchToBuff)
{
  Rig r;
  r.app.uart.inject_mode(Mode::AutoAim);
  r.steps(3, 1);
  ASSERT_EQ(r.aim_state(), TrackState::Tracking);
  const int aim_runs = r.app.aim_detector.runs.load();

  r.app.uart.inject_mode(Mode::SmallBuff);
  r.steps(4, 0, true);

  // 自瞄前端不再收到帧，后端状态也不再推进
  EXPECT_EQ(r.app.aim_detector.runs.load(), aim_runs);
  EXPECT_EQ(r.app.aim_tracker.runs.load(), aim_runs);
  EXPECT_EQ(r.app.camera_switch.to_buff.load(), 4);
  EXPECT_EQ(r.app.buff_detector.runs.load(), 4);
  EXPECT_EQ(r.app.buff_tracker.runs.load(), 4);
  EXPECT_EQ(r.buff_state(), BuffState::Track);

  // 大符链路写指令；自瞄不会再覆盖
  const Command last = r.app.uart.last_sent();
  EXPECT_EQ(last.source, CmdSource::Buff);
  EXPECT_TRUE(last.control);
  EXPECT_TRUE(last.shoot);
  EXPECT_EQ(r.app.gimbal.buff_cmds.load(), 4);
  EXPECT_EQ(r.app.gimbal.aim_cmds.load(), 3);
  EXPECT_EQ(r.app.gimbal.dropped.load(), 0);
  // 第 7 帧（id=6）角度 60 度，小符匀速：pose 0.1 + 0.01 * angle
  const auto log = r.app.uart.sent_log();
  EXPECT_NEAR(log.back().yaw, 0.1 + 0.01 * 60.0, 1e-9);
}

TEST(FullApp, SwitchBackToAimResumes)
{
  Rig r;
  r.app.uart.inject_mode(Mode::AutoAim);
  r.steps(3, 1);
  r.app.uart.inject_mode(Mode::SmallBuff);
  r.steps(2, 0, true);
  ASSERT_EQ(r.app.uart.last_sent().source, CmdSource::Buff);

  r.app.uart.inject_mode(Mode::AutoAim);
  r.steps(2, 1);

  EXPECT_EQ(r.app.uart.last_sent().source, CmdSource::Aim);
  EXPECT_EQ(r.app.aim_detector.runs.load(), 5);
  EXPECT_EQ(r.app.buff_detector.runs.load(), 2);
  // 回到自瞄后，目标之前已在 Tracking，继续跟踪
  EXPECT_EQ(r.aim_state(), TrackState::Tracking);
}

TEST(FullApp, SwitchToClient)
{
  Rig r;
  // 没有裁判帧：默认 Idle
  r.steps(3, 1);

  EXPECT_EQ(r.app.camera_switch.to_client.load(), 3);
  EXPECT_EQ(r.app.camera_switch.to_aim.load(), 0);
  EXPECT_EQ(r.app.camera_switch.to_buff.load(), 0);
  EXPECT_EQ(r.app.client.frames.load(), 3);
  EXPECT_EQ(r.app.client.last_frame_id.load(), 2);

  // 两条 Tracker 都没被叫醒，FSM 不推进，云台控制器没跑，串口没发出任何东西
  EXPECT_EQ(r.app.aim_tracker.runs.load(), 0);
  EXPECT_EQ(r.app.buff_tracker.runs.load(), 0);
  EXPECT_EQ(r.aim_state(), TrackState::Lost);
  EXPECT_EQ(r.buff_state(), BuffState::Lose);
  EXPECT_EQ(r.app.gimbal.runs.load(), 0);
  EXPECT_EQ(r.app.uart.sent_count.load(), 0);
}

TEST(FullApp, TrackerFsmLostAndReacquire)
{
  Rig r;
  r.app.uart.inject_mode(Mode::AutoAim);
  r.steps(1, 1);
  EXPECT_EQ(r.aim_state(), TrackState::Detecting);
  r.steps(2, 1);
  EXPECT_EQ(r.aim_state(), TrackState::Tracking);

  // 丢失：TempLost 期间继续跟随但不开火
  r.step(0);
  EXPECT_EQ(r.aim_state(), TrackState::TempLost);
  EXPECT_TRUE(r.app.uart.last_sent().control);
  EXPECT_FALSE(r.app.uart.last_sent().shoot);

  // 重新看到装甲板，回到 Tracking
  r.step(1);
  EXPECT_EQ(r.aim_state(), TrackState::Tracking);
  EXPECT_TRUE(r.app.uart.last_sent().shoot);

  // 连续丢失到 kTempLostMax 回 Lost，指令不再控制
  for (int i = 1; i < full_app::kTempLostMax; ++i) {
    r.step(0);
    EXPECT_EQ(r.aim_state(), TrackState::TempLost) << "miss " << i;
  }
  r.step(0);
  EXPECT_EQ(r.aim_state(), TrackState::Lost);
  EXPECT_FALSE(r.app.uart.last_sent().control);
  EXPECT_FALSE(r.app.uart.last_sent().shoot);
}

TEST(FullApp, DetectingFallsBackToLost)
{
  Rig r;
  r.app.uart.inject_mode(Mode::AutoAim);
  r.steps(2, 1);
  ASSERT_EQ(r.aim_state(), TrackState::Detecting);
  r.step(0);
  EXPECT_EQ(r.aim_state(), TrackState::Lost);
}

TEST(FullApp, OmniLostDecide)
{
  Rig r;
  r.app.uart.inject_mode(Mode::AutoAim);
  r.app.usb0.scene_armors = 2;
  r.step(0);

  // 主相机没有装甲板、侧视有：Lost → Switching，转头角来自全向决策
  EXPECT_EQ(r.aim_state(), TrackState::Switching);
  const Command c = r.app.uart.last_sent();
  EXPECT_EQ(c.source, CmdSource::Aim);
  EXPECT_TRUE(c.control);
  EXPECT_FALSE(c.shoot);
  // 0 号侧视偏左 0.8 + 装甲板相对角 0.2 + 云台姿态 0.1
  EXPECT_NEAR(c.yaw, 1.1, 1e-9);
  EXPECT_NEAR(c.pitch, 0.1, 1e-9);
  EXPECT_EQ(r.app.omni_det0.runs.load(), 1);
  EXPECT_EQ(r.app.omni_det1.runs.load(), 1);
  EXPECT_GE(r.app.omni_decider.valid_decisions.load(), 1);
}

TEST(FullApp, OmniPrefersMoreArmors)
{
  Rig r;
  r.app.uart.inject_mode(Mode::AutoAim);
  r.app.usb0.scene_armors = 1;
  r.app.usb1.scene_armors = 3;
  r.step(0);

  EXPECT_EQ(r.aim_state(), TrackState::Switching);
  // 1 号侧视偏右 -0.8 + 0.2 + 云台姿态 0.1
  EXPECT_NEAR(r.app.uart.last_sent().yaw, -0.5, 1e-9);
}

TEST(FullApp, OmniGivesWayToMainCamera)
{
  Rig r;
  r.app.uart.inject_mode(Mode::AutoAim);
  r.app.usb0.scene_armors = 2;
  r.step(0);
  ASSERT_EQ(r.aim_state(), TrackState::Switching);

  // 主相机重新看到装甲板：回到 Detecting，Tracking 之前不再用全向转头
  r.step(1);
  EXPECT_EQ(r.aim_state(), TrackState::Detecting);
  EXPECT_FALSE(r.app.uart.last_sent().control);

  // 全向目标消失、主相机也没有：回 Lost
  r.app.usb0.scene_armors = 0;
  r.step(0);
  EXPECT_EQ(r.aim_state(), TrackState::Lost);
  EXPECT_FALSE(r.app.uart.last_sent().control);
}

TEST(FullApp, ClientPublishesTargetInfoOncePerFrame)
{
  Rig r;
  r.app.uart.inject_mode(Mode::AutoAim);
  r.steps(4, 1);
  ASSERT_EQ(r.aim_state(), TrackState::Tracking);
  EXPECT_EQ(r.app.client.published.load(), 0);

  // 切到 Idle，图像改送客户端；客户端读到 Tracking 时写下的目标信息
  r.app.uart.inject_mode(Mode::Idle);
  r.step(1);
  EXPECT_EQ(r.app.client.frames.load(), 1);
  EXPECT_EQ(r.app.client.published.load(), 1);
  EXPECT_EQ(r.app.client.last_info_frame.load(), 3);

  // 同一份目标信息不重复发布
  r.step(1);
  EXPECT_EQ(r.app.client.frames.load(), 2);
  EXPECT_EQ(r.app.client.published.load(), 1);
}

TEST(FullApp, ClientNeverPublishesWithoutTracking)
{
  Rig r;
  r.steps(3, 1);
  EXPECT_EQ(r.app.client.frames.load(), 3);
  EXPECT_EQ(r.app.client.published.load(), 0);
}

TEST(FullApp, UartBusesReachGlobalMemory)
{
  Rig r;
  r.app.uart.inject_gimbal(5, GimbalPose{0.5, -0.1, 0.0, 24.0});
  r.app.uart.inject_chassis(5, full_app::ChassisState{1.0, 2.0, 3.0});
  r.app.uart.inject_mode(Mode::BigBuff, 1);
  r.app.uart.run();

  EXPECT_EQ(r.app.uart.rx_count.load(), 3);

  auto & gimbal = r.app.uart.gimbal;
  auto & chassis = r.app.uart.chassis;
  auto & referee = r.app.uart.referee;

  const auto pose = gimbal.at(refactor::Timestamp{5});
  ASSERT_TRUE(pose.has_value());
  EXPECT_DOUBLE_EQ(pose->get()->yaw, 0.5);
  EXPECT_DOUBLE_EQ(pose->get()->bullet_speed, 24.0);
  EXPECT_FALSE(gimbal.at(refactor::Timestamp{6}).has_value());

  const auto acc = chassis.at(refactor::Timestamp{5});
  ASSERT_TRUE(acc.has_value());
  EXPECT_DOUBLE_EQ(acc->get()->acc_z, 3.0);

  const auto ref = full_app::get_latest(referee);
  ASSERT_TRUE(ref.has_value());
  EXPECT_EQ(ref->mode, Mode::BigBuff);
  EXPECT_EQ(ref->right_down, 1);

  // 同一份 GlobalMemory：CameraSwitch / BuffTracker / GimbalController 各自持有的是同一个对象
  EXPECT_EQ(&r.app.camera_switch.referee, &referee);
  EXPECT_EQ(&r.app.buff_tracker.referee, &referee);
  EXPECT_EQ(&r.app.gimbal.referee, &referee);
  EXPECT_EQ(&r.app.aim_tracker.gimbal, &gimbal);
  EXPECT_EQ(&r.app.buff_tracker.gimbal, &gimbal);
}

TEST(FullApp, BigBuffUsesSineMode)
{
  Rig r;
  r.app.uart.inject_mode(Mode::BigBuff);
  r.steps(3, 0, true);

  const auto log = r.app.uart.sent_log();
  ASSERT_EQ(log.size(), 3u);
  // 大符不是匀速预测：yaw = pose 0.1 + 0.02 * sin(angle)，帧 2 的 angle 为 20 度
  EXPECT_NEAR(log[2].yaw, 0.1 + 0.02 * std::sin(20.0 * 3.14159265358979323846 / 180.0), 1e-9);
}

TEST(FullApp, BuffTemLoseThenLose)
{
  Rig r;
  r.app.uart.inject_mode(Mode::SmallBuff);
  r.steps(2, 0, true);
  ASSERT_EQ(r.buff_state(), BuffState::Track);

  r.step(0, false);
  EXPECT_EQ(r.buff_state(), BuffState::TemLose);
  EXPECT_TRUE(r.app.uart.last_sent().control);
  EXPECT_FALSE(r.app.uart.last_sent().shoot);

  for (int i = 1; i < full_app::kBuffTempLostMax; ++i) {
    r.step(0, false);
  }
  EXPECT_EQ(r.buff_state(), BuffState::Lose);
  EXPECT_FALSE(r.app.uart.last_sent().control);
}

TEST(FullApp, ImuMissStillRuns)
{
  Rig r;
  r.app.uart.inject_mode(Mode::AutoAim);
  for (int i = 0; i < 4; ++i) {
    r.step(1, false, /*imu=*/false);
  }

  EXPECT_EQ(r.app.aim_tracker.imu_hits.load(), 0);
  EXPECT_EQ(r.app.aim_tracker.imu_misses.load(), 4);
  EXPECT_EQ(r.aim_state(), TrackState::Tracking);
  // 没有姿态，退化为默认姿态 0：只剩装甲板相对角
  EXPECT_NEAR(r.app.uart.last_sent().yaw, 0.2, 1e-9);
  EXPECT_TRUE(r.app.uart.last_sent().shoot);
}

TEST(FullApp, ImuHitAndMissAreCountedPerFrame)
{
  Rig r;
  r.app.uart.inject_mode(Mode::AutoAim);
  r.step(1, false, true);
  r.step(1, false, false);
  r.step(1, false, true);
  EXPECT_EQ(r.app.aim_tracker.imu_hits.load(), 2);
  EXPECT_EQ(r.app.aim_tracker.imu_misses.load(), 1);
}

TEST(FullApp, TwoApplicationsDoNotInterfere)
{
  // Port 接线挂在 Application 实例上；两个 App 可同时活着，Topic 互不抢
  Rig a;
  Rig b;
  a.app.uart.inject_mode(Mode::AutoAim);
  a.steps(3, 1);
  EXPECT_EQ(a.aim_state(), TrackState::Tracking);

  b.app.uart.inject_mode(Mode::SmallBuff);
  b.steps(2, 0, true);
  EXPECT_EQ(b.buff_state(), BuffState::Track);
  EXPECT_EQ(b.app.aim_tracker.runs.load(), 0);
  EXPECT_EQ(a.aim_state(), TrackState::Tracking);
}

// ---------------------------------------------------------------------------
// 多线程：真实线程拓扑，中途切模式
// ---------------------------------------------------------------------------

TEST(FullApp, ThreadedStopAndModeSwitch)
{
  using namespace std::chrono_literals;
  Application app;
  app.use_shared_clock();
  app.hik.scene_armors = 1;
  app.usb0.scene_armors = 1;
  app.usb1.scene_armors = 2;

  // 自触发：自管线程，不用 TaskLoop
  full_app::SelfLoop<decltype(app.hik)> hik(app.hik, 500us);
  full_app::SelfLoop<decltype(app.uart)> uart(app.uart, 200us);
  full_app::SelfLoop<decltype(app.usb0)> usb0(app.usb0, 500us);
  full_app::SelfLoop<decltype(app.usb1)> usb1(app.usb1, 500us);
  full_app::SelfLoop<decltype(app.omni_decider)> decider(app.omni_decider, 500us);

  // 输入触发：TaskLoop
  refactor::TaskLoop<decltype(app.camera_switch)> sw(app.camera_switch);
  refactor::TaskLoop<decltype(app.aim_detector)> aim_det(app.aim_detector);
  refactor::TaskLoop<decltype(app.buff_detector)> buff_det(app.buff_detector);
  refactor::TaskLoop<decltype(app.client)> client(app.client);
  refactor::TaskLoop<decltype(app.omni_det0)> omni0(app.omni_det0);
  refactor::TaskLoop<decltype(app.omni_det1)> omni1(app.omni_det1);

  // 输入触发 Tracker + 接续的云台控制器：同线程 trk.run(); gimbal.run();
  full_app::ChainLoop<decltype(app.aim_tracker), decltype(app.gimbal)> aim_chain(
    app.aim_tracker, app.gimbal);
  full_app::ChainLoop<decltype(app.buff_tracker), decltype(app.gimbal)> buff_chain(
    app.buff_tracker, app.gimbal);

  app.uart.inject_mode(Mode::AutoAim);
  hik.start();
  uart.start();
  usb0.start();
  usb1.start();
  decider.start();
  sw.start();
  aim_det.start();
  buff_det.start();
  client.start();
  omni0.start();
  omni1.start();
  aim_chain.start();
  buff_chain.start();

  // 自瞄
  ASSERT_TRUE(wait_for(
    [&] { return app.gimbal.aim_cmds.load() >= 10 && app.uart.sent_count.load() >= 10; }, 5s));
  EXPECT_EQ(app.buff_detector.runs.load(), 0);
  EXPECT_EQ(app.client.frames.load(), 0);
  EXPECT_GT(app.omni_decider.valid_decisions.load(), 0);

  // 切大符
  app.hik.scene_rune = true;
  app.uart.inject_mode(Mode::SmallBuff);
  ASSERT_TRUE(wait_for([&] { return app.gimbal.buff_cmds.load() >= 10; }, 5s));
  EXPECT_EQ(app.uart.last_sent().source, CmdSource::Buff);

  // 切回自瞄
  const int aim_before = app.gimbal.aim_cmds.load();
  app.uart.inject_mode(Mode::AutoAim);
  ASSERT_TRUE(wait_for([&] { return app.gimbal.aim_cmds.load() >= aim_before + 10; }, 5s));

  // 切到 Idle：图像送客户端
  app.uart.inject_mode(Mode::Idle);
  ASSERT_TRUE(wait_for([&] { return app.client.frames.load() >= 10; }, 5s));
  EXPECT_GE(app.client.published.load(), 1);

  // 停机：自触发先停，输入触发按下游优先停，避免上游把下游的门铃永久置位
  hik.request_stop();
  usb0.request_stop();
  usb1.request_stop();
  decider.request_stop();
  aim_chain.request_stop();
  buff_chain.request_stop();
  aim_det.request_stop();
  buff_det.request_stop();
  client.request_stop();
  sw.request_stop();
  omni0.request_stop();
  omni1.request_stop();
  uart.request_stop();

  hik.join();
  usb0.join();
  usb1.join();
  decider.join();
  aim_chain.join();
  buff_chain.join();
  aim_det.join();
  buff_det.join();
  client.join();
  sw.join();
  omni0.join();
  omni1.join();
  uart.join();

  // 三条通路都真的跑过
  EXPECT_GT(app.aim_tracker.runs.load(), 0);
  EXPECT_GT(app.buff_tracker.runs.load(), 0);
  EXPECT_GT(app.camera_switch.to_aim.load(), 0);
  EXPECT_GT(app.camera_switch.to_buff.load(), 0);
  EXPECT_GT(app.camera_switch.to_client.load(), 0);
  // 共享时钟下，IMU 多数能 at(t) 命中
  EXPECT_GT(app.aim_tracker.imu_hits.load(), 0);
}

}  // namespace
