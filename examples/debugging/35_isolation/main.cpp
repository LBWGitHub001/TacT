#include "application.hpp"

#include <string_view>
#include <thread>

int main(int argc, char ** argv)
{
  lesson_35_isolation::Application first;
  lesson_35_isolation::Application second;
  const int rounds = argc == 2 && std::string_view(argv[1]) == "--fast" ? 2 : 10;
  first.configure(2 * rounds, 1, "first=");
  second.configure(rounds, 2, "second=");
  first.init();
  second.init();
  std::jthread worker([&] { first.spin(); });
  second.spin();
  worker.join();
  const int a = first.getComponent<lesson_35_isolation::Receiver>().result;
  const int b = second.getComponent<lesson_35_isolation::Receiver>().result;
  std::cout << "first=" << a << " second=" << b << '\n';
  return a == 2 * rounds && b == rounds ? 0 : 1;
}
