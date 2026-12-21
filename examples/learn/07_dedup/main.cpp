#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  learn_07_dedup::Application app;
  auto & detector = app.getComponent<learn_07_dedup::Detector>();
  auto & replay = app.getComponent<learn_07_dedup::Replay>();
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") replay.limit = 4;
    if (arg == "--bus") detector.use_bus = true;
  }
  app.init();
  app.spin();
  std::cout << "produced=" << detector.produced << " duplicates=" << detector.duplicates
            << std::endl;
  return detector.produced == 3 && detector.duplicates >= 1 ? 0 : 1;
}
