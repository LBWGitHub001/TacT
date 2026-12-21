#include "application.hpp"

#include <string_view>
#include <thread>

int main(int argc, char ** argv)
{
  lesson_35_isolation::Application first;
  lesson_35_isolation::Application second;
  const int rounds = argc == 2 && std::string_view(argv[1]) == "--fast" ? 2 : 10;
  first.receiver.limit = 2 * rounds;
  second.receiver.limit = rounds;
  second.receiver.label = "second=";
  second.camera.divider = 2;
  first.init();
  second.init();
  std::jthread worker([&] { first.spin(); });
  second.spin();
  worker.join();
  std::cout << "first=" << first.receiver.result << " second=" << second.receiver.result << '\n';
  return first.receiver.result == 2 * rounds && second.receiver.result == rounds ? 0 : 1;
}
