#include "application.hpp"

#include <iostream>
#include <string_view>

int main(int argc, char ** argv)
{
  lesson_36_run_budget::Application app;
  app.diagnostics.run_budget = std::chrono::milliseconds(40);
  for (int i = 1; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") app.detector.limit = 4;
    if (arg == "--slow") app.detector.slow = true;
  }
  app.init();
  app.spin();
  std::cout << "processed=" << app.detector.processed << '\n';
  return app.detector.processed == app.detector.limit ? 0 : 1;
}
