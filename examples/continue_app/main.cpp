#include <chrono>
#include <cstdio>
#include <iostream>
#include <thread>

#include "application.hpp"
#include "chain_loop.hpp"

int main()
{
  continue_app::Application app;
  std::cout << "struct_info:\n" << app.struct_info();

  // 相机和串口各自一条线程（Timer / Input 都会自己等）；检测线程用 ChainLoop，
  // 接续的 Solver / Aimer 不另开线程，跟在 detector.run() 后面。
  continue_app::ChainLoop chain(app);
  std::thread camera([&] { app.camera.spin(); });
  std::thread uart([&] { app.sink.spin(); });
  chain.start();

  std::this_thread::sleep_for(std::chrono::milliseconds(200));

  app.camera.request_stop();
  chain.request_stop();
  app.sink.request_stop();
  camera.join();
  chain.join();
  uart.join();

  const auto log = app.sink.sent_log();
  std::printf(
    "frames=%d detector=%d solver=%d aimer=%d sent=%d torn=%d\n", app.camera.next_id.load(),
    app.detector.runs.load(), app.solver.runs.load(), app.aimer.runs.load(), app.sink.sent.load(),
    chain.torn.load());
  if (!log.empty()) {
    const auto & last = log.back();
    std::printf("last command: frame=%d control=%d yaw=%.2f pitch=%.2f\n", last.frame_id,
                last.control ? 1 : 0, last.yaw, last.pitch);
  }
  const bool same_thread = app.detector.thread_tag.load() == app.solver.thread_tag.load() &&
                           app.solver.thread_tag.load() == app.aimer.thread_tag.load();
  std::printf("detector/solver/aimer same thread: %s\n", same_thread ? "yes" : "no");
  return app.sink.sent.load() > 0 && chain.torn.load() == 0 && same_thread ? 0 : 1;
}
