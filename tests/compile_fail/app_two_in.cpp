#include "framework/core/check/check_application.hpp"
#include "framework/preset/module/module.hpp"

struct Topic {};

struct Dummy : tact::Application<>
{};

struct A : tact::Module<Dummy, tact::InputTrigger, tact::InPort<int, Topic>>
{};

struct B : tact::Module<Dummy, tact::InputTrigger, tact::InPort<int, Topic>>
{};

static_assert(tact::check_application<A, B>());

int main() {}
