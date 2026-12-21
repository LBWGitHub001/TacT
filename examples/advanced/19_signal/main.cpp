#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_19_signal::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.reset.limit = 2;
  app.init();
  app.spin();
  return app.reset.count == app.reset.limit ? 0 : 1;
}
