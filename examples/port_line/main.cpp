#include <chrono>
#include <thread>
#include <iostream>

#include "application.hpp"

int main()
{
  port_line::Application app;
  app.init();
  std::cout << "struct_info:\n" << app.struct_info();
  std::cout << "struct_symbol:\n" << app.struct_symbol();
  std::cout << "struct_for_view:\n" << app.struct_for_view();
  std::thread spinner([&] { app.spin(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(300));
  app.request_stop();
  spinner.join();
  return app.convolve.count > 0 ? 0 : 1;
}
