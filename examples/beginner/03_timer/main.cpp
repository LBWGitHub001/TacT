#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_03_timer::Application app;
  auto & clock = app.getComponent<lesson_03_timer::Metronome>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") clock.limit = 10;
  app.init();
  app.spin();
  return clock.ticks == clock.limit ? 0 : 1;
}
