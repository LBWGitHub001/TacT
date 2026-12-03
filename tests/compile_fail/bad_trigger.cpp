#include "framework/module/module.hpp"

struct T {};

struct Dummy : refactor::Application<>
{};

struct Bad : refactor::Module<Dummy, int, refactor::OutPort<int, T>>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
