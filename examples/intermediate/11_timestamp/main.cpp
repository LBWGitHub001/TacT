#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_11_timestamp::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.aim.limit = 2;
  app.init();
  app.spin();
  return app.aim.result == 12 + 20 * (app.aim.limit - 1) ? 0 : 1;
}
