#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_25_tracking::Application app;
  auto & tracker = app.getComponent<lesson_25_tracking::Tracker>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") tracker.limit = 2;
  app.init();
  app.spin();
  return tracker.valid && tracker.received == 3 * tracker.limit ? 0 : 1;
}
