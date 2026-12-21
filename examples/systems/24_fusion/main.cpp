#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_24_fusion::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.fusion.limit = 2;
  app.init();
  app.spin();
  return app.fusion.valid && app.fusion.misses == app.fusion.limit ? 0 : 1;
}
