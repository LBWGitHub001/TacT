#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_33_init_order::Application app;
  auto & counter = app.getComponent<lesson_33_init_order::Counter>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") counter.limit = 2;
  try
  {
    app.spin_once();
    return 1;
  }
  catch (const std::logic_error &)
  {
    std::cout << "rejected=1" << std::endl;
  }
  app.init();
  app.spin();
  return counter.ticks == counter.limit ? 0 : 1;
}
