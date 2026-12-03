#include "framework/plugin/enable_memory.hpp"
#include "framework/plugin/plugin.hpp"

struct T {};

using OnlyMemory = refactor::Plugin<
  refactor::Highest,
  refactor::layer::Application,
  refactor::enable_memory<refactor::Global>>;

int main()
{
  OnlyMemory host;
  (void)host.CreateGlobalBus<int, T>();
}
