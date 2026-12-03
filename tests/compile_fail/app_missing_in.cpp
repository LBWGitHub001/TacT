#include "framework/check/check_application.hpp"
#include "framework/module/module.hpp"

struct Topic {};

struct Dummy : ckyf::Application<>
{};

struct OnlyOut : ckyf::Module<Dummy, ckyf::SelfTrigger, ckyf::OutPort<int, Topic>>
{};

static_assert(ckyf::check_application<OnlyOut>());

int main() {}
