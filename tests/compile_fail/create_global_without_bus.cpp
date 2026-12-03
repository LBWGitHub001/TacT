#include "framework/plugin/enable_memory.hpp"
#include "framework/plugin/plugin.hpp"

struct T {};

using OnlyMemory = ckyf::Plugin<
  ckyf::Highest,
  ckyf::layer::Application,
  ckyf::enable_memory<ckyf::Global>>;

int main()
{
  OnlyMemory host;
  (void)host.CreateGlobalBus<int, T>();
}
