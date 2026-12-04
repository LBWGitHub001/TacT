#include "framework/preset/memory/global_memory.hpp"

struct T {};

int main()
{
  tact::GlobalMemory<int, T> mem{4};
  tact::GlobalBus<int, T> & bus = mem;
  tact::GlobalBus<int, T>::WriteOnly first(bus);
  tact::GlobalBus<int, T>::WriteOnly second = first;  // 写权限不能复制
  (void)second;
}
