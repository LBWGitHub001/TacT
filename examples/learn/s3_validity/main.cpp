#include "application.hpp"
#include <string_view>

int main(int argc, char ** argv)
{
  (void)argc;
  (void)argv;
  learn_s3_validity::Application app;
  auto & fusion = app.getComponent<learn_s3_validity::Fusion>();
  app.init();
  app.spin();
  return fusion.valid == 1 && fusion.invalid == 2 && fusion.duplicates >= 1 ? 0 : 1;
}
