#include "tact/core/check/check_application.hpp"
#include "tact/component/module.hpp"

struct Topic {};

struct Dummy : tact::Application<>
{};

struct OnlyOut : tact::Module<Dummy, tact::SelfTrigger, tact::TypedStrictOutPort<int, Topic>>
{};

static_assert(tact::check_application<OnlyOut>());

int main() {}
