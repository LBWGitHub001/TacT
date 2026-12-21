#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_12_parameter::Application app;
  auto & gain = app.getComponent<lesson_12_parameter::Gain>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") gain.limit = 2;
  app.init();
  app.spin();
  return gain.scaled == 3 * gain.limit ? 0 : 1;
}
