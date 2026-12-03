#include "framework/memory/global_memory.hpp"
#include "framework/memory/pick_memory.hpp"

struct T {};
struct U {};

int main()
{
  ckyf::GlobalMemory<int, T> mem{1};
  (void)ckyf::pick_memory<U>(mem);
}
