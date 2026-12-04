#include "framework/core/memory/bus.hpp"

struct T {};

int main()
{
  tact::GlobalBus<int, T> bus;
  (void)bus;
}
