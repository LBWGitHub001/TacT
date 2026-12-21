#include "application.hpp"
#include <string_view>

int main(int argc, char ** argv)
{
  learn_12_replay::Application app;
  auto & uart = app.getComponent<learn_12_replay::UartSink>();
  auto & detector = app.getComponent<learn_12_replay::Detector>();
  (void)argc;
  (void)argv;
  app.init();
  app.spin();
  std::cout << "correction=" << uart.correction << " valid=" << uart.accepted
            << " invalid=" << uart.rejected << std::endl;
  return uart.accepted == 1 && uart.rejected == 2 && uart.correction == 10 &&
                 detector.duplicates >= 1
             ? 0
             : 1;
}
