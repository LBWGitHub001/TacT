#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_23_camera::Application app;
  auto & preview = app.getComponent<lesson_23_camera::Preview>();
  auto & recorder = app.getComponent<lesson_23_camera::Recorder>();
  auto & driver = app.getComponent<lesson_23_camera::FrameSource>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") driver.limit = 2;
  app.init();
  app.spin();
  return preview.result == 40 + 2 * driver.limit &&
                 recorder.result == 39 + 2 * driver.limit
             ? 0
             : 1;
}
