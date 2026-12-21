#include "application.hpp"
#include <string_view>

int main(int argc, char ** argv)
{
  learn_s1_two_modules::Application app;
  auto & receiver = app.getComponent<learn_s1_two_modules::Receiver>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") receiver.limit = 2;
  app.init();
  app.spin();
  return receiver.result == 6 + receiver.limit ? 0 : 1;
}
