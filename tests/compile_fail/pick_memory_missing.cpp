#include "framework/preset/memory/global_memory.hpp"
#include "framework/core/memory/pick_memory.hpp"

struct T {};
struct U {};

int main()
{
  tact::GlobalMemory<int, T> mem{1};
  (void)tact::pick_memory<U>(mem);
}
