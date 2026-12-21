#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  bool fast = false;
  bool command = false;
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") fast = true;
    if (arg == "--command") command = true;
  }
  if (command)
  {
    learn_10_backpressure::CommandApp app;
    auto & controller = app.getComponent<learn_10_backpressure::Controller>();
    if (fast) controller.limit = 4;
    app.init();
    app.spin();
    std::cout << "confirmed=" << controller.confirmed << std::endl;
    return controller.confirmed == controller.limit ? 0 : 1;
  }
  learn_10_backpressure::PreviewApp app;
  auto & camera = app.getComponent<learn_10_backpressure::PreviewCamera>();
  auto & sink = app.getComponent<learn_10_backpressure::PreviewSink>();
  if (fast) camera.limit = 8;
  app.init();
  app.spin();
  std::cout << "latest=" << sink.last << " skipped=" << sink.skipped << std::endl;
  return sink.last > sink.reads && sink.skipped > 0 ? 0 : 1;
}
