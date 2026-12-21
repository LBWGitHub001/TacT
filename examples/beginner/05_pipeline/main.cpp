#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_05_pipeline::Application app;
  auto & receiver = app.getComponent<lesson_05_pipeline::Receiver>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") receiver.limit = 2;
  app.init();
  app.spin();
  return receiver.result == 4 + receiver.limit ? 0 : 1;
}
