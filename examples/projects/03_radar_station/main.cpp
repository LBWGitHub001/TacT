#include "application.hpp"

#include <string_view>
#include <thread>

int main(int argc, char ** argv)
{
  bool fast = false;
  bool swap = false;
  bool drop = false;
  bool isolate = false;
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") fast = true;
    if (arg == "--swap") swap = true;
    if (arg == "--drop") drop = true;
    if (arg == "--isolate") isolate = true;
  }
  const auto configure = [&](project_03_radar_station::Application & app, int seed)
  {
    auto & replay = app.getComponent<project_03_radar_station::Replay>();
    auto & watchdog = app.getComponent<project_03_radar_station::Watchdog>();
    replay.swap = swap;
    replay.drop = drop;
    replay.limit = fast ? 2 : 6;
    watchdog.limit = fast ? 40 : 80;
    replay.seed = seed;
  };
  if (isolate)
  {
    project_03_radar_station::Application first;
    project_03_radar_station::Application second;
    configure(first, 0);
    configure(second, 10);
    first.getComponent<project_03_radar_station::Replay>().swap = false;
    first.getComponent<project_03_radar_station::Replay>().drop = false;
    second.getComponent<project_03_radar_station::Replay>().swap = false;
    second.getComponent<project_03_radar_station::Replay>().drop = false;
    first.init();
    second.init();
    std::jthread worker([&] { first.spin(); });
    second.spin();
    worker.join();
    const int a = first.getComponent<project_03_radar_station::Fusion>().paired;
    const int b = second.getComponent<project_03_radar_station::Fusion>().paired;
    std::cout << "first=" << a << " second=" << b << std::endl;
    return a > 0 && b > 0 ? 0 : 1;
  }
  project_03_radar_station::Application app;
  configure(app, 0);
  app.init();
  app.spin();
  auto & fusion = app.getComponent<project_03_radar_station::Fusion>();
  auto & tracker = app.getComponent<project_03_radar_station::Tracker>();
  std::cout << "paired=" << fusion.paired << " mismatches=" << fusion.mismatches
            << " reports=" << tracker.reports << std::endl;
  if (swap || drop) return fusion.mismatches >= 1 ? 0 : 1;
  return fusion.paired >= 1 && tracker.reports == fusion.paired ? 0 : 1;
}
