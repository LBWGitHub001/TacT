#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_15_fanout::Application app;
  auto & preview = app.getComponent<lesson_15_fanout::Preview>();
  auto & recorder = app.getComponent<lesson_15_fanout::Recorder>();
  auto & driver = app.getComponent<lesson_15_fanout::FrameSource>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") driver.limit = 2;
  app.init();
  app.spin();
  return preview.result == 2 * driver.limit - 1 &&
                 recorder.result == 2 * driver.limit
             ? 0
             : 1;
}
