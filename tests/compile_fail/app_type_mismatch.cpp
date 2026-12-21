#include "tact/core/check/check_application.hpp"
#include "tact/component/module.hpp"
#include "tact/trigger/input_trigger.hpp"

struct Topic {};

struct Dummy : tact::Application<>
{};

struct Src : tact::Module<Dummy, tact::SelfTrigger, tact::TypedOutPort<int, Topic>>
{};

struct Dst : tact::Module<Dummy, tact::InputTrigger<Topic>, tact::TypedInPort<double, Topic>>
{};

static_assert(tact::check_application<Src, Dst>());

int main() {}
