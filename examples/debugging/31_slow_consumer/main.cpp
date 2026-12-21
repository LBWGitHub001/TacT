#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_31_slow_consumer::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.receiver.limit = 2;
  app.init();
  app.spin();
  return app.receiver.result > app.receiver.reads ? 0 : 1;
}
