#include "framework/core/memory/local_bus.hpp"

struct T {};

int main()
{
  tact::LocalBus<int, T> bus;
  (void)bus;
}
