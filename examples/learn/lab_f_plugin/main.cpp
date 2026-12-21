#include "application.hpp"
#include <string_view>
#include <thread>

int main(int argc, char ** argv)
{
  const int limit = argc == 2 && std::string_view(argv[1]) == "--fast" ? 2 : 6;
  learn_lab_f_plugin::Application first;
  learn_lab_f_plugin::Application second;
  first.getComponent<learn_lab_f_plugin::Heartbeat>().limit = limit;
  second.getComponent<learn_lab_f_plugin::Heartbeat>().limit = limit;
  first.init();
  second.init();
  std::jthread worker([&] { first.spin(); });
  second.spin();
  worker.join();
  const int a = first.getComponent<learn_lab_f_plugin::Probe>().boots;
  const int b = second.getComponent<learn_lab_f_plugin::Probe>().boots;
  std::cout << "first=" << a << " second=" << b << std::endl;
  return a == 1 && b == 1 ? 0 : 1;
}
