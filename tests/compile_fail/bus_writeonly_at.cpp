#include "framework/core/data/timestamp.hpp"
#include "framework/preset/memory/global_memory.hpp"

struct T {};

int main()
{
  tact::GlobalMemory<int, T> mem{4};
  tact::GlobalBus<int, T> & bus = mem;
  tact::GlobalBus<int, T>::WriteOnly writer(bus);
  (void)writer.at(tact::Timestamp{1});  // 只写句柄没有 at
}
