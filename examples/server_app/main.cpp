#include <chrono>
#include <cstdio>
#include <iostream>
#include <thread>

#include "application.hpp"

int main()
{
  server_app::Application app;
  app.init();
  std::cout << app.struct_info() << std::endl;
  std::thread spinner([&] { app.spin(); });
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
  while (app.caller.count.load() < server_app::kQueryCount &&
         std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  app.request_stop();
  spinner.join();
  std::printf(
    "count=%d last_n=%d last_value=%d\n", app.caller.count.load(), app.caller.last_n.load(),
    app.caller.last_value.load());
  return app.caller.count.load() == server_app::kQueryCount ? 0 : 1;
}
