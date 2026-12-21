#include "application.hpp"
#include <string_view>

int main(int argc, char ** argv)
{
  learn_s2_capture::Application app;
  auto & replay = app.getComponent<learn_s2_capture::Replay>();
  auto & detector = app.getComponent<learn_s2_capture::Detector>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast")
  {
    replay.limit = 2;
    detector.limit = 2;
  }
  app.init();
  app.spin();
  return detector.last == 41 + replay.limit && detector.received == replay.limit ? 0 : 1;
}
