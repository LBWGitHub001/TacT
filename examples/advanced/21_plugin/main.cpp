#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_21_plugin::Application app;
  auto & probe = app.getComponent<lesson_21_plugin::Probe>();
  auto & heartbeat = app.getComponent<lesson_21_plugin::Heartbeat>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") heartbeat.limit = 2;
  app.init();
  std::cout << "boots=" << probe.boots << std::endl;
  app.spin();
  return probe.boots == 1 && heartbeat.ticks == heartbeat.limit ? 0 : 1;
}
