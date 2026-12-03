#include "framework/module/module.hpp"

struct T1 {};
struct T2 {};

struct Dummy : refactor::Application<>
{};

struct Bad : refactor::Module<
               Dummy,
               refactor::InputTrigger,
               refactor::InPort<int, T1>,
               refactor::InPort<int, T2>>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
