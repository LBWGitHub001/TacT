#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_14_outputs::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.camera.limit = 2;
  app.init();
  app.spin();
  return app.preview.result == 41 + app.camera.limit && app.recorder.result == 41 + app.camera.limit
             ? 0
             : 1;
}
