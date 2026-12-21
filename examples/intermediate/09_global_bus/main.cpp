#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_09_global_bus::Application app;
  auto & aim = app.getComponent<lesson_09_global_bus::Aim>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") aim.limit = 2;
  app.init();
  app.spin();
  return aim.result == 14 + aim.limit ? 0 : 1;
}
