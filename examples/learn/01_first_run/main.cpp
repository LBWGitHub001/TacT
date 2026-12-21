#include "application.hpp"

#include <string>
#include <string_view>

int main(int argc, char ** argv)
{
  learn_01_first_run::Application app;
  auto & heartbeat = app.getComponent<learn_01_first_run::Heartbeat>();
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") heartbeat.limit = 2;
    if (arg.rfind("--limit=", 0) == 0) heartbeat.limit = std::stoi(std::string(arg.substr(8)));
  }
  std::cout << "phase=main before_init ticks=" << heartbeat.ticks << std::endl;
  app.init();
  app.spin();
  std::cout << "phase=main after_spin ticks=" << heartbeat.ticks << std::endl;
  return heartbeat.ticks == heartbeat.limit ? 0 : 1;
}
