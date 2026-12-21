#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_18_device::Application app;
  auto & receiver = app.getComponent<lesson_18_device::Receiver>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") receiver.limit = 2;
  app.init();
  app.spin();
  return receiver.result == 41 + receiver.limit ? 0 : 1;
}
