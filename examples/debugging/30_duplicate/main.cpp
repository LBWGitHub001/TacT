#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_30_duplicate::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.limit = 2;
  app.init();
  app.spin();
  const bool complete = app.preview.result == 2 * app.limit - 1 &&
                        app.archive.result == 2 * app.limit;
  return complete ? 0 : 1;
}
