#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_24_fusion::Application app;
  auto & fusion = app.getComponent<lesson_24_fusion::Fusion>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") fusion.limit = 2;
  app.init();
  app.spin();
  return fusion.valid && fusion.misses == fusion.limit ? 0 : 1;
}
