#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_22_live_parameters::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.monitor.limit = 2;
  app.init();
  app.spin();
  return app.monitor.valid && app.monitor.gain == 6 + app.monitor.limit ? 0 : 1;
}
