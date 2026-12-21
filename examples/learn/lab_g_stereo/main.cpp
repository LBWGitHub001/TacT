#include "application.hpp"
#include <string_view>

int main(int argc, char ** argv)
{
  learn_lab_g_stereo::Application app;
  auto & stereo = app.getComponent<learn_lab_g_stereo::Stereo>();
  auto & source = app.getComponent<learn_lab_g_stereo::StereoSource>();
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") stereo.limit = 2;
    if (arg == "--drop") source.drop = true;
    if (arg == "--swap") source.swap = true;
  }
  app.init();
  app.spin();
  if (source.swap || source.drop) return stereo.mismatches >= 1 ? 0 : 1;
  return stereo.valid && stereo.paired == 41 + stereo.limit ? 0 : 1;
}
