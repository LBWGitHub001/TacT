#include "application.hpp"
#include <string_view>

int main(int argc, char ** argv)
{
  learn_lab_a_fanout::Application app;
  auto & source = app.getComponent<learn_lab_a_fanout::FrameSource>();
  auto & preview = app.getComponent<learn_lab_a_fanout::Preview>();
  auto & recorder = app.getComponent<learn_lab_a_fanout::Recorder>();
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") source.limit = 4;
    if (arg == "--no-record") source.record = false;
  }
  app.init();
  app.spin();
  std::cout << "preview_n=" << preview.count << " record_n=" << recorder.count << std::endl;
  if (!source.record) return preview.count == source.limit && recorder.count == 0 ? 0 : 1;
  return preview.count == source.limit && recorder.count == source.limit ? 0 : 1;
}
