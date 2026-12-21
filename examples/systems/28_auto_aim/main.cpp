#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_28_auto_aim::Application app;
  auto & uart = app.getComponent<lesson_28_auto_aim::UartSink>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") uart.limit = 2;
  app.init();
  app.spin();
  return uart.valid && uart.accepted == uart.limit &&
                 uart.rejected == 2 * uart.limit
             ? 0
             : 1;
}
