#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_17_service::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.client.limit = 10;
  app.init();
  app.spin();
  return app.client.valid && app.client.replies == app.client.limit ? 0 : 1;
}
