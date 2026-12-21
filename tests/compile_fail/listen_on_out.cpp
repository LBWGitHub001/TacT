#include "tact/component/module.hpp"
#include "tact/trigger/input_trigger.hpp"

struct Dummy : tact::Application<>
{};

struct Bad : tact::Module<Dummy, tact::Listen<"Raw">, tact::OutPort<int, "Raw">>
{
  using Module::Module;
};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
