#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_30_duplicate::Application app;
  auto & preview = app.getComponent<lesson_30_duplicate::Preview>();
  auto & archive = app.getComponent<lesson_30_duplicate::Archive>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.limit = 2;
  app.init();
  app.spin();
  const bool complete = preview.result == 2 * app.limit - 1 &&
                        archive.result == 2 * app.limit;
  return complete ? 0 : 1;
}
