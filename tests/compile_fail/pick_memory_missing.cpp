#include "framework/memory/global_memory.hpp"
#include "framework/memory/pick_memory.hpp"

struct T {};
struct U {};

int main()
{
  refactor::GlobalMemory<int, T> mem{1};
  (void)refactor::pick_memory<U>(mem);
}
