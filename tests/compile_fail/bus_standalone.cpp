#include "framework/memory/bus.hpp"

struct T {};

int main()
{
  refactor::GlobalBus<int, T> bus;
  (void)bus;
}
