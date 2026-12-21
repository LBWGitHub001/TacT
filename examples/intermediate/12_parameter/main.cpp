#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_12_parameter::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.gain.limit = 2;
  app.init();
  app.spin();
  return app.gain.scaled == 3 * app.gain.limit ? 0 : 1;
}
