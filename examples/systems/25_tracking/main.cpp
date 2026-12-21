#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_25_tracking::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.tracker.limit = 2;
  app.init();
  app.spin();
  return app.tracker.valid && app.tracker.received == 3 * app.tracker.limit ? 0 : 1;
}
