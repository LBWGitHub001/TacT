#include "application.hpp"
#include <string_view>

int main(int argc, char ** argv)
{
  learn_lab_e_signal::Application app;
  auto & capture = app.getComponent<learn_lab_e_signal::Capture>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") capture.limit = 2;
  app.init();
  app.spin();
  return capture.frames == capture.limit ? 0 : 1;
}
