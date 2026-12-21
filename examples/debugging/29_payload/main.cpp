#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_29_payload::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.receiver.limit = 2;
  app.init();
  app.spin();
  return app.receiver.result == 6 + app.receiver.limit ? 0 : 1;
}
