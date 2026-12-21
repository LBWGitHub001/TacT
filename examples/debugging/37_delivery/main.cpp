#include "application.hpp"

#include <iostream>
#include <string_view>

int main(int argc, char ** argv)
{
  lesson_37_delivery::Application app;
  app.diagnostics.delivery_budget = std::chrono::milliseconds(40);
  for (int i = 1; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") app.controller.limit = 4;
    if (arg == "--slow") app.motor.slow = true;
  }
  app.init();
  app.spin();
  std::cout << "confirmed=" << app.controller.confirmed << '\n';
  return app.controller.confirmed == app.controller.limit && app.motor.last == app.controller.confirmed ? 0 : 1;
}
