#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_20_custom_trigger::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.capture.limit = 2;
  app.init();
  app.spin();
  return app.capture.frames == app.capture.limit ? 0 : 1;
}
