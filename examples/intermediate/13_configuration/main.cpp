#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_13_configuration::Application app;
  auto & camera = app.getComponent<lesson_13_configuration::Camera>();
  auto & tracker = app.getComponent<lesson_13_configuration::Tracker>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") tracker.limit = 2;
  app.init();
  app.spin();
  return camera.value == 8 && tracker.value == 4 &&
                 tracker.visible == (tracker.limit > 4)
             ? 0
             : 1;
}
