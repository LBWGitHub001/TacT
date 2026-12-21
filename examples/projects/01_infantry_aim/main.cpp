#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  project_01_infantry_aim::Application app;
  auto & replay = app.getComponent<project_01_infantry_aim::Replay>();
  auto & uart = app.getComponent<project_01_infantry_aim::Uart>();
  auto & detector = app.getComponent<project_01_infantry_aim::Detector>();
  auto & camera = app.getComponent<project_01_infantry_aim::Camera>();
  auto & recorder = app.getComponent<project_01_infantry_aim::Recorder>();
  auto & preview = app.getComponent<project_01_infantry_aim::Preview>();
  auto & probe = app.getComponent<project_01_infantry_aim::Probe>();
  auto & watchdog = app.getComponent<project_01_infantry_aim::Watchdog>();
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") watchdog.limit = 40;
    if (arg == "--cut") replay.cut = true;
    if (arg == "--no-record") replay.record = false;
  }
  app.init();
  app.spin();
  std::cout << "correction=" << uart.correction << " valid=" << uart.accepted
            << " invalid=" << uart.rejected << " produced=" << detector.produced
            << " duplicates=" << detector.duplicates << " published=" << camera.published
            << " preview_n=" << preview.count << " record_n=" << recorder.count
            << " boots=" << probe.boots << " exposure=" << replay.exposure << std::endl;
  if (replay.cut) return camera.published == 0 ? 0 : 1;
  if (!replay.record) return preview.count >= 3 && recorder.count == 0 ? 0 : 1;
  return uart.accepted == 1 && uart.rejected == 2 && uart.correction == 10 &&
                 detector.duplicates >= 1 && probe.boots == 1
             ? 0
             : 1;
}
