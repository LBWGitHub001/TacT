#include "framework/core/check/check_application.hpp"
#include "framework/preset/module/module.hpp"

struct Topic {};

struct Dummy : tact::Application<>
{};

struct OnlyIn : tact::Module<Dummy, tact::InputTrigger, tact::InPort<int, Topic>>
{};

static_assert(tact::check_application<OnlyIn>());

int main() {}
