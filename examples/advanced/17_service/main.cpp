#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_17_service::Application app;
  auto & client = app.getComponent<lesson_17_service::Client>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") client.limit = 10;
  app.init();
  app.spin();
  return client.valid && client.replies == client.limit ? 0 : 1;
}
