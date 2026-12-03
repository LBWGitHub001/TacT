#include "framework/module/module.hpp"

struct T {};

struct Dummy : ckyf::Application<>
{};

struct Bad : ckyf::Module<Dummy, int, ckyf::OutPort<int, T>>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
