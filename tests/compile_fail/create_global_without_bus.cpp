#include "tact/core/plugin/enable_memory.hpp"
#include "tact/core/plugin/plugin.hpp"

struct T {};

using OnlyMemory = tact::Plugin<
  tact::Highest,
  tact::layer::Application,
  tact::enable_memory<tact::Global>>;

int main()
{
  OnlyMemory host;
  (void)host.CreateGlobalBus<int, T>();
}
