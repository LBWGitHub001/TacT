#include <chrono>
#include <thread>
#include <iostream>

#include "application.hpp"

int main()
{
  port_line::Application app;
  std::cout << app.struct_info();
  std::cout << app.struct_symbol();
  std::thread spinner([&] { app.spin(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(300));
  app.request_stop();
  spinner.join();
  return app.convolve.count > 0 ? 0 : 1;
}
