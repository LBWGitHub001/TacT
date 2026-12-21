#include "application.hpp"

#include <iostream>
#include <string_view>

int main(int argc, char ** argv)
{
  lesson_37_delivery::Application app;
  auto & controller = app.getComponent<lesson_37_delivery::Controller>();
  auto & motor = app.getComponent<lesson_37_delivery::Motor>();
  app.diagnostics.delivery_budget = std::chrono::milliseconds(40);
  for (int i = 1; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") controller.limit = 4;
    if (arg == "--slow") motor.slow = true;
  }
  app.init();
  app.spin();
  std::cout << "confirmed=" << controller.confirmed << '\n';
  return controller.confirmed == controller.limit && motor.last == controller.confirmed ? 0 : 1;
}
