#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_01_hello::Application app;
  auto & heartbeat = app.getComponent<lesson_01_hello::Heartbeat>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") heartbeat.limit = 2;
  app.init();
  app.spin();
  return heartbeat.ticks == heartbeat.limit ? 0 : 1;
}
