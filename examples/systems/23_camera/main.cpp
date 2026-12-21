#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_23_camera::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.driver.limit = 2;
  app.init();
  app.spin();
  return app.preview.result == 40 + 2 * app.driver.limit &&
                 app.recorder.result == 39 + 2 * app.driver.limit
             ? 0
             : 1;
}
