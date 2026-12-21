#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_22_live_parameters::Application app;
  auto & monitor = app.getComponent<lesson_22_live_parameters::Monitor>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") monitor.limit = 2;
  app.init();
  app.spin();
  return monitor.valid && monitor.gain == 6 + monitor.limit ? 0 : 1;
}
