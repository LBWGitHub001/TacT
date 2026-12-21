#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_13_configuration::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.tracker.limit = 2;
  app.init();
  app.spin();
  return app.camera.value == 8 && app.tracker.value == 4 &&
                 app.tracker.visible == (app.tracker.limit > 4)
             ? 0
             : 1;
}
