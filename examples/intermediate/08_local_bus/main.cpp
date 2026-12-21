#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_08_local_bus::Application app;
  auto & tracker = app.getComponent<lesson_08_local_bus::Tracker>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") tracker.limit = 2;
  app.init();
  app.spin();
  return tracker.state.value() == tracker.limit ? 0 : 1;
}
