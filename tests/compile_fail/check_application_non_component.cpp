#include "tact/tact.hpp"

struct NotAComponent {};

int main()
{
  static_assert(tact::check_application<NotAComponent>());
  return 0;
}
