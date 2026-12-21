#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_27_stereo::Application app;
  auto & stereo = app.getComponent<lesson_27_stereo::Stereo>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") stereo.limit = 2;
  app.init();
  app.spin();
  return stereo.valid && stereo.pairs == stereo.limit ? 0 : 1;
}
