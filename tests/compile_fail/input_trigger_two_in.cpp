#include "framework/preset/module/module.hpp"

struct T1 {};
struct T2 {};

struct Dummy : tact::Application<>
{};

struct Bad : tact::Module<
               Dummy,
               tact::InputTrigger,
               tact::InPort<int, T1>,
               tact::InPort<int, T2>>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
