#include "framework/core/check/check_application.hpp"
#include "framework/preset/module/module.hpp"

struct Topic {};

struct Dummy : tact::Application<>
{};

struct OnlyOut : tact::Module<Dummy, tact::SelfTrigger, tact::OutPort<int, Topic>>
{};

static_assert(tact::check_application<OnlyOut>());

int main() {}
