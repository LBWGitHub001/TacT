#include "framework/core/data/timestamp.hpp"
#include "framework/preset/memory/global_memory.hpp"

struct T {};

int main()
{
  tact::GlobalMemory<int, T> mem{4};
  tact::GlobalBus<int, T> & bus = mem;
  tact::GlobalBus<int, T>::ReadOnly reader(bus);
  reader.put(tact::Timestamp{1}, 1);  // 只读句柄没有 put
}
