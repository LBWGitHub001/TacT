#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_03_timer::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.clock.limit = 10;
  app.init();
  app.spin();
  return app.clock.ticks == app.clock.limit ? 0 : 1;
}
