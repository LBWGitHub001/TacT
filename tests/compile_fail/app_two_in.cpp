#include "framework/check/check_application.hpp"
#include "framework/module/module.hpp"

struct Topic {};

struct Dummy : refactor::Application<>
{};

struct A : refactor::Module<Dummy, refactor::InputTrigger, refactor::InPort<int, Topic>>
{};

struct B : refactor::Module<Dummy, refactor::InputTrigger, refactor::InPort<int, Topic>>
{};

static_assert(refactor::check_application<A, B>());

int main() {}
