#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_34_shutdown::Application app;
  auto & idle = app.getComponent<lesson_34_shutdown::Idle>();
  auto & watchdog = app.getComponent<lesson_34_shutdown::Watchdog>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") watchdog.remaining = 10;
  app.init();
  app.spin();
  const auto result = idle.calls;
  std::cout << "idle_calls=" << result << '\n';
  return result == 0 ? 0 : 1;
}
