#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  bool fast = false;
  std::string mode = "initial";
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") fast = true;
    if (arg == "--empty") mode = "empty";
    if (arg == "--unbound") mode = "unbound";
  }
  if (mode == "unbound")
  {
    learn_08_pose::UnboundApp app;
    auto & aim = app.getComponent<learn_08_pose::Aim>();
    aim.bind = false;
    if (fast) aim.limit = 2;
    app.init();
    app.spin();
    const bool hit = aim.error.find("TACT-E4009") != std::string::npos ||
                     aim.error.find("未绑定") != std::string::npos;
    std::cout << "unbound_ok=" << hit << std::endl;
    return hit ? 0 : 1;
  }
  if (mode == "empty")
  {
    learn_08_pose::EmptyApp app;
    auto & aim = app.getComponent<learn_08_pose::Aim>();
    if (fast) aim.limit = 4;
    app.init();
    app.spin();
    std::cout << "missing=" << aim.missing << " recovered=" << aim.recovered << std::endl;
    return aim.missing >= 1 && aim.recovered == 15 ? 0 : 1;
  }
  learn_08_pose::BoundApp app;
  auto & aim = app.getComponent<learn_08_pose::Aim>();
  if (fast) aim.limit = 2;
  app.init();
  app.spin();
  std::cout << "initial=" << aim.recovered << " missing=" << aim.missing << std::endl;
  return aim.recovered >= 8 && aim.missing == 0 ? 0 : 1;
}
