#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_34_shutdown::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.watchdog.remaining = 10;
  app.init();
  app.spin();
  const auto result = app.idle.calls;
  std::cout << "idle_calls=" << result << '\n';
  return result == 0 ? 0 : 1;
}
