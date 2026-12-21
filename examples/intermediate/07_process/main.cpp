#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_07_process::Application app;
  auto & detector = app.getComponent<lesson_07_process::Detector>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") detector.limit = 2;
  app.init();
  app.spin();
  return detector.error == 6 + detector.limit ? 0 : 1;
}
