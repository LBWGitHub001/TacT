#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_14_outputs::Application app;
  auto & camera = app.getComponent<lesson_14_outputs::Camera>();
  auto & preview = app.getComponent<lesson_14_outputs::Preview>();
  auto & recorder = app.getComponent<lesson_14_outputs::Recorder>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") camera.limit = 2;
  app.init();
  app.spin();
  return preview.result == 41 + camera.limit && recorder.result == 41 + camera.limit
             ? 0
             : 1;
}
