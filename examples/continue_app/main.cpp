#include <chrono>
#include <cstdio>
#include <iostream>
#include <thread>

#include "application.hpp"

int main()
{
  continue_app::Application app;
  app.init();
  std::cout << "struct_info:\n" << app.struct_info();

  std::thread spinner([&] { app.spin(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(200));
  app.request_stop();
  spinner.join();

  const auto log = app.sink.sent_log();
  std::printf(
    "frames=%d detector=%d solver=%d aimer=%d sent=%d\n", app.camera.next_id.load(),
    app.detector.runs.load(), app.detector.solver.runs.load(), app.detector.aimer.runs.load(),
    app.sink.sent.load());
  if (!log.empty()) {
    const auto & last = log.back();
    std::printf("last command: frame=%d control=%d yaw=%.2f pitch=%.2f\n", last.frame_id,
                last.control ? 1 : 0, last.yaw, last.pitch);
  }
  const bool same_thread =
    app.detector.thread_tag.load() == app.detector.solver.thread_tag.load() &&
    app.detector.solver.thread_tag.load() == app.detector.aimer.thread_tag.load();
  std::printf("detector/solver/aimer same thread: %s\n", same_thread ? "yes" : "no");
  return app.sink.sent.load() > 0 && same_thread ? 0 : 1;
}
