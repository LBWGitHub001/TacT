#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_11_timestamp::Application app;
  auto & aim = app.getComponent<lesson_11_timestamp::Aim>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") aim.limit = 2;
  app.init();
  app.spin();
  return aim.result == 12 + 20 * (aim.limit - 1) ? 0 : 1;
}
