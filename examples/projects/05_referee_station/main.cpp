#include "application.hpp"

#include <string>
#include <string_view>
#include <thread>

int main(int argc, char ** argv)
{
  bool fast = false;
  bool isolate = false;
  bool live = true;
  const std::string path = tact::config_path(argc, argv, "hp_warn: 50\n");
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") fast = true;
    if (arg == "--isolate") isolate = true;
    if (arg == "--no-live") live = false;
  }
  if (path.empty()) return 0;
  const std::string yaml = path;
  const auto configure = [&](project_05_referee_station::Application & app)
  {
    auto & tuner = app.getComponent<project_05_referee_station::Tuner>();
    auto & watchdog = app.getComponent<project_05_referee_station::Watchdog>();
    tuner.live = live;
    tuner.limit = fast ? 3 : 6;
    watchdog.limit = fast ? 40 : 80;
  };
  if (isolate)
  {
    project_05_referee_station::Application first(yaml);
    project_05_referee_station::Application second("hp_warn: 20\n");
    configure(first);
    configure(second);
    first.getComponent<project_05_referee_station::Tuner>().live = false;
    second.getComponent<project_05_referee_station::Tuner>().live = false;
    first.init();
    second.init();
    std::jthread worker([&] { first.spin(); });
    second.spin();
    worker.join();
    const int a = first.getComponent<project_05_referee_station::Tuner>().before;
    const int b = second.getComponent<project_05_referee_station::Tuner>().before;
    std::cout << "first=" << a << " second=" << b << std::endl;
    return a != b && a > 0 && b > 0 ? 0 : 1;
  }
  project_05_referee_station::Application app(yaml);
  configure(app);
  auto & hud = app.getComponent<project_05_referee_station::Hud>();
  auto & log = app.getComponent<project_05_referee_station::Log>();
  auto & probe = app.getComponent<project_05_referee_station::Probe>();
  auto & tuner = app.getComponent<project_05_referee_station::Tuner>();
  app.init();
  app.spin();
  std::cout << "phase=" << hud.last_phase << " hud_n=" << hud.count << " log_n=" << log.count
            << " boots=" << probe.boots << " warn=" << tuner.after << std::endl;
  return hud.last_phase == 9 && hud.count >= 1 && probe.boots == 1 ? 0 : 1;
}
