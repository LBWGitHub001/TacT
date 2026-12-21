#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_19_signal::Application app;
  auto & reset = app.getComponent<lesson_19_signal::Reset>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") reset.limit = 2;
  app.init();
  app.spin();
  return reset.count == reset.limit ? 0 : 1;
}
