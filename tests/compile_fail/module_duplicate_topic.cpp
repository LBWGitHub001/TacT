#include "framework/preset/module/module.hpp"

struct Topic {};

struct Dummy : tact::Application<>
{};

struct Bad : tact::Module<
               Dummy,
               tact::SelfTrigger,
               tact::OutPort<int, Topic>,
               tact::InPort<int, Topic>>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
