#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_10_initial::Application app;
  auto & aim = app.getComponent<lesson_10_initial::Aim>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") aim.limit = 2;
  app.init();
  app.spin();
  return aim.result == 8 && aim.error == aim.limit - 1 ? 0 : 1;
}
