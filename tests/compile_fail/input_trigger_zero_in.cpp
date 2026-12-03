#include "framework/module/module.hpp"

struct Dummy : ckyf::Application<>
{};

struct Bad : ckyf::Module<Dummy, ckyf::InputTrigger>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
