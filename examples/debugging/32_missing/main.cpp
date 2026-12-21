#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_32_missing::Application app;
  auto & aim = app.getComponent<lesson_32_missing::Aim>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") aim.limit = 2;
  app.init();
  app.spin();
  return aim.missing && aim.result == 14 + aim.limit ? 0 : 1;
}
