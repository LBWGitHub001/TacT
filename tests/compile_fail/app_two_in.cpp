#include "framework/check/check_application.hpp"
#include "framework/module/module.hpp"

struct Topic {};

struct Dummy : ckyf::Application<>
{};

struct A : ckyf::Module<Dummy, ckyf::InputTrigger, ckyf::InPort<int, Topic>>
{};

struct B : ckyf::Module<Dummy, ckyf::InputTrigger, ckyf::InPort<int, Topic>>
{};

static_assert(ckyf::check_application<A, B>());

int main() {}
