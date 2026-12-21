#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_20_custom_trigger::Application app;
  auto & capture = app.getComponent<lesson_20_custom_trigger::Capture>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") capture.limit = 2;
  app.init();
  app.spin();
  return capture.frames == capture.limit ? 0 : 1;
}
