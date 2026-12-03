#include "framework/module/module.hpp"

struct Dummy : refactor::Application<>
{};

struct Bad : refactor::Module<Dummy, refactor::InputTrigger>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
