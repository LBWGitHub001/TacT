#include "framework/preset/memory/global_memory.hpp"

struct T {};

int main()
{
  tact::GlobalMemory<int, T> mem{4};
  const tact::GlobalBus<int, T> & bus = mem;
  tact::GlobalBus<int, T>::WriteOnly writer(bus);  // const Bus 只能得到读句柄
  (void)writer;
}
