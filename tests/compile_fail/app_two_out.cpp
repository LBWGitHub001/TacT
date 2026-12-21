#include "tact/core/check/check_application.hpp"
#include "tact/component/module.hpp"

struct Topic {};

struct Dummy : tact::Application<>
{};

struct A : tact::Module<Dummy, tact::SelfTrigger, tact::TypedOutPort<int, Topic>>
{};

struct B : tact::Module<Dummy, tact::SelfTrigger, tact::TypedOutPort<int, Topic>>
{};

static_assert(tact::check_application<A, B>());

int main() {}
