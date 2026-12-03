#include "framework/check/check_application.hpp"
#include "framework/module/module.hpp"

struct Topic {};

struct Dummy : refactor::Application<>
{};

struct OnlyOut : refactor::Module<Dummy, refactor::SelfTrigger, refactor::OutPort<int, Topic>>
{};

static_assert(refactor::check_application<OnlyOut>());

int main() {}
