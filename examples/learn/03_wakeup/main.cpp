#include "application.hpp"

#include <string>
#include <string_view>

namespace
{
void apply_fast(learn_03_wakeup::Camera & camera, learn_03_wakeup::Watchdog & watchdog)
{
  camera.pause_after = 1;
  camera.drain_ticks = 2;
  camera.pause_ticks = 5;
  camera.resume_count = 1;
  watchdog.limit = 60;
}

template <typename Detector>
int summarize(const char * group, learn_03_wakeup::Camera & camera, Detector & detector)
{
  const int published = learn_03_wakeup::probe.published.load();
  const int runs = detector.runs;
  const int distinct = detector.distinct;
  const int pause_runs =
      learn_03_wakeup::probe.runs_pause_exit.load() - learn_03_wakeup::probe.runs_pause_enter.load();
  const int pause_distinct = learn_03_wakeup::probe.distinct_pause_exit.load() -
                             learn_03_wakeup::probe.distinct_pause_enter.load();
  std::cout << "group=" << group << " published=" << published << " detector_runs=" << runs
            << " distinct=" << distinct << " pause_runs=" << pause_runs
            << " pause_distinct=" << pause_distinct << std::endl;
  const bool recovered = distinct >= camera.pause_after + camera.resume_count;
  const bool pause_ok = (group[0] == 'A') ? (pause_runs > 0) : (pause_runs <= 2);
  return published >= 2 && recovered && pause_ok && distinct == published ? 0 : 1;
}
}  // namespace

int main(int argc, char ** argv)
{
  bool fast = false;
  bool health = false;
  std::string group = "A";
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") fast = true;
    if (arg == "--health") health = true;
    if (arg == "--group=A" || arg == "A") group = "A";
    if (arg == "--group=B" || arg == "B") group = "B";
  }
  learn_03_wakeup::reset_probe();
  if (health)
  {
    learn_03_wakeup::HealthApp app;
    auto & camera = app.getComponent<learn_03_wakeup::Camera>();
    auto & detector = app.getComponent<learn_03_wakeup::ListenDetector>();
    auto & watchdog = app.getComponent<learn_03_wakeup::Watchdog>();
    camera.group = "H";
    detector.group = "H";
    if (fast) apply_fast(camera, watchdog);
    app.init();
    app.spin();
    std::cout << "group=H health_reports=" << app.getComponent<learn_03_wakeup::Health>().reports
              << std::endl;
    return summarize("H", camera, detector);
  }
  if (group == "B")
  {
    learn_03_wakeup::ListenApp app;
    auto & camera = app.getComponent<learn_03_wakeup::Camera>();
    auto & detector = app.getComponent<learn_03_wakeup::ListenDetector>();
    auto & watchdog = app.getComponent<learn_03_wakeup::Watchdog>();
    camera.group = "B";
    detector.group = "B";
    if (fast) apply_fast(camera, watchdog);
    app.init();
    app.spin();
    return summarize("B", camera, detector);
  }
  learn_03_wakeup::TimerApp app;
  auto & camera = app.getComponent<learn_03_wakeup::Camera>();
  auto & detector = app.getComponent<learn_03_wakeup::TimerDetector>();
  auto & watchdog = app.getComponent<learn_03_wakeup::Watchdog>();
  camera.group = "A";
  detector.group = "A";
  if (fast) apply_fast(camera, watchdog);
  app.init();
  app.spin();
  return summarize("A", camera, detector);
}
