#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_01_hello::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.heartbeat.limit = 2;
  app.init();
  app.spin();
  return app.heartbeat.ticks == app.heartbeat.limit ? 0 : 1;
}
