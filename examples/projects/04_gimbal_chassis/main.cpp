#include "application.hpp"

#include <chrono>
#include <string_view>

int main(int argc, char ** argv)
{
  project_04_gimbal_chassis::Application app;
  auto & operator_ = app.getComponent<project_04_gimbal_chassis::Operator>();
  auto & motor = app.getComponent<project_04_gimbal_chassis::GimbalFollow>();
  auto & watchdog = app.getComponent<project_04_gimbal_chassis::Watchdog>();
  auto & replay = app.getComponent<project_04_gimbal_chassis::Replay>();
  bool slow = false;
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast")
    {
      operator_.limit = 2;
      replay.limit = 4;
      watchdog.limit = 40;
    }
    if (arg == "--slow") slow = true;
  }
  motor.slow = slow;
  app.diagnostics.run_budget = std::chrono::milliseconds(40);
  app.diagnostics.delivery_budget = std::chrono::milliseconds(40);
  app.init();
  app.spin();
  std::cout << "gimbal=" << operator_.gimbal << " chassis=" << operator_.chassis
            << " confirmed=" << operator_.confirmed << " imu=" << replay.tick << std::endl;
  return operator_.confirmed >= 1 ? 0 : 1;
}
