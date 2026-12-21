#include "tact/component/module.hpp"

struct Topic {};

struct Dummy : tact::Application<>
{};

struct Bad : tact::Module<
               Dummy,
               tact::SelfTrigger,
               tact::TypedOutPort<int, Topic>,
               tact::TypedInPort<int, Topic>>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
