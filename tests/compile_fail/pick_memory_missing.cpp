#include "tact/memory/global_memory.hpp"
#include "tact/core/memory/pick_memory.hpp"

struct T {};
struct U {};

int main()
{
  tact::GlobalMemory<int, T> mem{1};
  (void)tact::pick_memory<U>(mem);
}
