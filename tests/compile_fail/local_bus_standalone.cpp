#include "framework/memory/local_bus.hpp"

struct T {};

int main()
{
  refactor::LocalBus<int, T> bus;
  (void)bus;
}
