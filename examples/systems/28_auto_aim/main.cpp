#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_28_auto_aim::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.uart.limit = 2;
  app.init();
  app.spin();
  return app.uart.valid && app.uart.accepted == app.uart.limit &&
                 app.uart.rejected == 2 * app.uart.limit
             ? 0
             : 1;
}
