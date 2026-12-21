#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_10_initial::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.aim.limit = 2;
  app.init();
  app.spin();
  return app.aim.result == 8 && app.aim.error == app.aim.limit - 1 ? 0 : 1;
}
