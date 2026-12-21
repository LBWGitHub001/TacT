#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_21_plugin::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.heartbeat.limit = 2;
  app.init();
  std::cout << "boots=" << app.probe.boots << std::endl;
  app.spin();
  return app.probe.boots == 1 && app.heartbeat.ticks == app.heartbeat.limit ? 0 : 1;
}
