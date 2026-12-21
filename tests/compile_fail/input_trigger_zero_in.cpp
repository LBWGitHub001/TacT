#include "tact/component/module.hpp"
#include "tact/trigger/input_trigger.hpp"

struct Missing {};
struct Other {};

struct Dummy : tact::Application<>
{};

struct Bad : tact::Module<Dummy, tact::InputTrigger<Missing>, tact::TypedInPort<int, Other>>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
