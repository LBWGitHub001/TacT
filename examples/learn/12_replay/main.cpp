#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  learn_12_replay::Application app;
  auto & replay = app.getComponent<learn_12_replay::Replay>();
  auto & uart = app.getComponent<learn_12_replay::UartSink>();
  auto & detector = app.getComponent<learn_12_replay::Detector>();
  auto & camera = app.getComponent<learn_12_replay::Camera>();
  bool variant = false;
  bool load = false;
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast")
    {
    }
    if (arg == "--variant") variant = true;
    if (arg == "--load") load = true;
    if (arg == "--cut") replay.cut = true;
  }
  if (variant)
  {
    replay.events[0] = {{50, 330, true}, 2};
    replay.events[1] = {{51, 330, true}, std::nullopt};
    replay.events[2] = {{52, 330, false}, 9};
    replay.events[3] = {{52, 330, false}, std::nullopt};
  }
  if (load)
  {
    replay.events[0] = {{42, 327, true}, 3};
    replay.events[1] = {{43, 327, true}, 3};
    replay.events[2] = {{44, 327, true}, 3};
    replay.events[3] = {{45, 327, true}, 3};
  }
  app.init();
  app.spin();
  std::cout << "correction=" << uart.correction << " valid=" << uart.accepted
            << " invalid=" << uart.rejected << " produced=" << detector.produced
            << " duplicates=" << detector.duplicates << " published=" << camera.published
            << " processed=" << detector.processed << " received=" << uart.received << std::endl;
  if (replay.cut) return 0;
  if (variant)
  {
    return uart.accepted == 1 && uart.rejected == 2 && uart.correction == 12 &&
                   detector.duplicates >= 1
               ? 0
               : 1;
  }
  if (load)
  {
    return detector.produced == 4 && uart.accepted == 4 ? 0 : 1;
  }
  return uart.accepted == 1 && uart.rejected == 2 && uart.correction == 10 &&
                 detector.duplicates >= 1 && detector.produced == 3
             ? 0
             : 1;
}
