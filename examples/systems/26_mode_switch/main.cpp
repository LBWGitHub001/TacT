#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_26_mode_switch::Application app;
  auto & receiver = app.getComponent<lesson_26_mode_switch::Receiver>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") receiver.limit = 2;
  app.init();
  app.spin();
  return receiver.valid && receiver.received == 2 * receiver.limit ? 0 : 1;
}
