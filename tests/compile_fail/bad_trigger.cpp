#include "framework/preset/module/module.hpp"

struct T {};

struct Dummy : tact::Application<>
{};

struct Bad : tact::Module<Dummy, int, tact::OutPort<int, T>>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
