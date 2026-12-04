#include "framework/core/check/check_application.hpp"
#include "framework/preset/module/module.hpp"

struct Topic {};

struct Dummy : tact::Application<>
{};

struct Src : tact::Module<Dummy, tact::SelfTrigger, tact::OutPort<int, Topic>>
{};

struct Dst : tact::Module<Dummy, tact::InputTrigger, tact::InPort<double, Topic>>
{};

static_assert(tact::check_application<Src, Dst>());

int main() {}
