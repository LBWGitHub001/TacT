#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_15_fanout::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.driver.limit = 2;
  app.init();
  app.spin();
  return app.preview.result == 2 * app.driver.limit - 1 &&
                 app.recorder.result == 2 * app.driver.limit
             ? 0
             : 1;
}
