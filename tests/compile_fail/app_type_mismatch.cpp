#include "framework/check/check_application.hpp"
#include "framework/module/module.hpp"

struct Topic {};

struct Dummy : refactor::Application<>
{};

struct Src : refactor::Module<Dummy, refactor::SelfTrigger, refactor::OutPort<int, Topic>>
{};

struct Dst : refactor::Module<Dummy, refactor::InputTrigger, refactor::InPort<double, Topic>>
{};

static_assert(refactor::check_application<Src, Dst>());

int main() {}
