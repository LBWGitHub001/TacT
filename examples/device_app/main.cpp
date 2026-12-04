#include <chrono>
#include <cstdio>
#include <iostream>
#include <thread>

#include "application.hpp"

int main()
{
  device_app::Application app;
  app.init();
  std::cout << app.struct_info() << std::endl;
  std::thread spinner([&] { app.spin(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(80));
  app.request_stop();
  spinner.join();
  std::printf("count=%d last=%d\n", app.sink.count.load(), app.sink.last_id.load());
  return app.sink.count.load() > 0 ? 0 : 1;
}
