#include "application.hpp"
#include <string_view>

int main(int argc, char ** argv)
{
  learn_lab_h_tracking::Application app;
  auto & tracker = app.getComponent<learn_lab_h_tracking::Tracker>();
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") tracker.limit = 6;
    if (arg == "--switch") tracker.mode = 1;
  }
  app.init();
  app.spin();
  std::cout << "locked=" << tracker.locked << " received=" << tracker.received << std::endl;
  return tracker.received >= tracker.limit ? 0 : 1;
}
