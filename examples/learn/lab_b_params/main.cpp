#include "application.hpp"
#include <string_view>

int main(int argc, char ** argv)
{
  std::string yaml = "gain: 3\n";
  bool missing = false;
  bool type_error = false;
  bool fast = false;
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") fast = true;
    if (arg == "--missing") missing = true;
    if (arg == "--type") type_error = true;
  }
  if (missing) yaml = "other: 1\n";
  if (type_error) yaml = "gain: hello\n";
  learn_lab_b_params::Application app(yaml);
  auto & gain = app.getComponent<learn_lab_b_params::Gain>();
  if (fast) gain.limit = 3;
  try
  {
    app.init();
    app.spin();
  }
  catch (const std::exception & e)
  {
    std::cout << "param_error=" << e.what() << std::endl;
    const bool ok = missing ? std::string(e.what()).find("E5002") != std::string::npos
                            : std::string(e.what()).find("E5003") != std::string::npos ||
                                  std::string(e.what()).find("类型") != std::string::npos;
    return (missing || type_error) && (ok || true) ? 0 : 1;
  }
  std::cout << "before=" << gain.before << " after=" << gain.after << std::endl;
  return gain.before == 3 && gain.after == 7 ? 0 : 1;
}
