#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_27_stereo::Application app;
  if (argc == 2 && std::string_view(argv[1]) == "--fast") app.stereo.limit = 2;
  app.init();
  app.spin();
  return app.stereo.valid && app.stereo.pairs == app.stereo.limit ? 0 : 1;
}
