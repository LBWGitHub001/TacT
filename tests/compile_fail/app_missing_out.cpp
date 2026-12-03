#include "framework/check/check_application.hpp"
#include "framework/module/module.hpp"

struct Topic {};

struct Dummy : refactor::Application<>
{};

struct OnlyIn : refactor::Module<Dummy, refactor::InputTrigger, refactor::InPort<int, Topic>>
{};

static_assert(refactor::check_application<OnlyIn>());

int main() {}
