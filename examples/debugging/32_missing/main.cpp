#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_32_missing::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.aim.limit = 2;
  app.init();
  app.spin();
  return app.aim.missing && app.aim.result == 14 + app.aim.limit ? 0 : 1;
}
