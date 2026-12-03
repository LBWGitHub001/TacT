#include "framework/check/check_application.hpp"
#include "framework/module/module.hpp"

struct Topic {};

struct Dummy : ckyf::Application<>
{};

struct Src : ckyf::Module<Dummy, ckyf::SelfTrigger, ckyf::OutPort<int, Topic>>
{};

struct Dst : ckyf::Module<Dummy, ckyf::InputTrigger, ckyf::InPort<double, Topic>>
{};

static_assert(ckyf::check_application<Src, Dst>());

int main() {}
