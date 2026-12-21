#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_07_process::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.detector.limit = 2;
  app.init();
  app.spin();
  return app.detector.error == 6 + app.detector.limit ? 0 : 1;
}
