#include "framework/preset/module/module.hpp"

struct Dummy : tact::Application<>
{};

struct Bad : tact::Module<Dummy, tact::InputTrigger>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
