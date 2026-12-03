#include "framework/memory/bus.hpp"

struct T {};

int main()
{
  ckyf::GlobalBus<int, T> bus;
  (void)bus;
}
