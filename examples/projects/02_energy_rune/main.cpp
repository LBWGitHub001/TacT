#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  project_02_energy_rune::Application app;
  auto & driver = app.getComponent<project_02_energy_rune::Driver>();
  auto & striker = app.getComponent<project_02_energy_rune::Striker>();
  auto & activator = app.getComponent<project_02_energy_rune::Activator>();
  auto & watchdog = app.getComponent<project_02_energy_rune::Watchdog>();
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast")
    {
      driver.limit = 4;
      striker.limit = 2;
      watchdog.limit = 40;
    }
    if (arg == "--large") driver.large = true;
  }
  app.init();
  app.spin();
  std::cout << "mode=" << (driver.large ? "large" : "small") << " hits=" << striker.hits
            << " activations=" << activator.activations << " window=" << striker.last_window
            << std::endl;
  return striker.hits >= 1 && activator.activations == striker.hits ? 0 : 1;
}
