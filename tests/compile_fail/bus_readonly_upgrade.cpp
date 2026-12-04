#include "framework/preset/memory/global_memory.hpp"

struct T {};

int main()
{
  tact::GlobalMemory<int, T> mem{4};
  tact::GlobalBus<int, T> & bus = mem;
  tact::GlobalBus<int, T>::ReadOnly reader(bus);
  tact::GlobalBus<int, T>::ReadWrite upgraded(reader);  // 只读句柄不能升级
  (void)upgraded;
}
