#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  bool process = false;
  bool fast = false;
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") fast = true;
    if (arg == "--process") process = true;
  }
  if (process)
  {
    learn_04_threads::ProcessApp app;
    auto & replay = app.getComponent<learn_04_threads::Replay>();
    auto & sink = app.getComponent<learn_04_threads::Sink>();
    if (fast)
    {
      replay.limit = 2;
      sink.limit = 2;
    }
    app.init();
    app.spin();
    std::cout << "mode=process offset=" << sink.last << " received=" << sink.received << std::endl;
    return sink.last == 7 && sink.received == replay.limit ? 0 : 1;
  }
  learn_04_threads::ModuleApp app;
  auto & source = app.getComponent<learn_04_threads::Source>();
  auto & sink = app.getComponent<learn_04_threads::Sink>();
  if (fast)
  {
    source.limit = 2;
    sink.limit = 2;
  }
  app.init();
  app.spin();
  std::cout << "mode=module offset=" << sink.last << " received=" << sink.received << std::endl;
  return sink.last == 7 && sink.received == source.limit ? 0 : 1;
}
