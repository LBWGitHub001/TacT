#include "tact/core/check/check_application.hpp"
#include "tact/component/module.hpp"
#include "tact/trigger/input_trigger.hpp"

struct Topic {};

struct Dummy : tact::Application<>
{};

struct OnlyIn : tact::Module<Dummy, tact::InputTrigger<Topic>, tact::TypedInPort<int, Topic>>
{};

static_assert(tact::check_application<OnlyIn>());

int main() {}
