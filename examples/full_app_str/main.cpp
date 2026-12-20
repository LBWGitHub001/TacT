#include <cstdio>

#include "application.hpp"
#include "pump.hpp"

namespace
{

using full_app_str::Application;

/// 下位机先发 IMU 再出帧：相机无时钟时，下一帧的时间戳就是它的帧号。
void frame(Application & app, full_app_str::SyncPump<Application> & pump, int armors, bool rune)
{
  app.hik.scene_armors = armors;
  app.hik.scene_rune = rune;
  app.uart.inject_gimbal(app.hik.next_id.load(), full_app_str::GimbalPose{0.1, 0.0, 0.0, 25.0});
  pump.step();
}

void report(const char * phase, Application & app)
{
  const full_app_str::Command last = app.uart.last_sent();
  std::printf(
    "%-10s route(aim=%d buff=%d client=%d) aim_fsm=%-9s buff_fsm=%-8s sent=%d last(%s ctrl=%d shoot=%d "
    "yaw=%.2f) client_published=%d\n",
    phase, app.camera_switch.to_aim.load(), app.camera_switch.to_buff.load(),
    app.camera_switch.to_client.load(),
    full_app_str::to_string(app.aim_tracker.fsm->get() ? app.aim_tracker.fsm->get()->state
                                                   : full_app_str::TrackState::Lost),
    full_app_str::to_string(app.buff_tracker.fsm->get() ? app.buff_tracker.fsm->get()->state
                                                    : full_app_str::BuffState::Lose),
    app.uart.sent_count.load(), full_app_str::to_string(last.source), last.control, last.shoot,
    last.yaw, app.client.published.load());
}

}  // namespace

int main()
{
  Application app;
  app.init();
  full_app_str::SyncPump<Application> pump(app);

  app.uart.inject_mode(full_app_str::Mode::AutoAim);
  for (int i = 0; i < 5; ++i) {
    frame(app, pump, 1, false);
  }
  report("auto_aim", app);
  const bool aim_ok = app.aim_tracker.fsm->get() != nullptr &&
                      app.aim_tracker.fsm->get()->state == full_app_str::TrackState::Tracking &&
                      app.uart.last_sent().source == full_app_str::CmdSource::Aim &&
                      app.uart.last_sent().shoot;

  app.uart.inject_mode(full_app_str::Mode::SmallBuff);
  for (int i = 0; i < 4; ++i) {
    frame(app, pump, 0, true);
  }
  report("small_buff", app);
  const bool buff_ok = app.buff_tracker.fsm->get() != nullptr &&
                       app.buff_tracker.fsm->get()->state == full_app_str::BuffState::Track &&
                       app.uart.last_sent().source == full_app_str::CmdSource::Buff;

  app.uart.inject_mode(full_app_str::Mode::Idle);
  for (int i = 0; i < 2; ++i) {
    frame(app, pump, 1, false);
  }
  report("idle", app);
  const bool client_ok = app.client.frames.load() == 2 && app.client.published.load() == 1;

  return aim_ok && buff_ok && client_ok ? 0 : 1;
}
