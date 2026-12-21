#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  learn_09_sync::Application app;
  auto & fusion = app.getComponent<learn_09_sync::Fusion>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast")
  {
    app.getComponent<learn_09_sync::Replay>().limit = 2;
  }
  app.init();
  app.spin();
  std::cout << "yaw=" << fusion.matched << " misses=" << fusion.misses << std::endl;
  return fusion.matched == 12 && fusion.misses == 1 ? 0 : 1;
}
