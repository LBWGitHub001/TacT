#include "framework/memory/local_bus.hpp"

struct T {};

int main()
{
  ckyf::LocalBus<int, T> bus;
  (void)bus;
}
