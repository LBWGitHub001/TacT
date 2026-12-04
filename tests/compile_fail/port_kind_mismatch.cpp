#include "tact/component/module.hpp"
#include "tact/core/check/check_application.hpp"
#include "tact/port/ports.hpp"

struct Topic
{};

struct Dummy : tact::Application<>
{};

struct StreamOut : tact::Module<Dummy, tact::SelfTrigger, tact::OutPort<int, Topic>>
{
  using Module::Module;
};

struct ReliableIn : tact::Module<Dummy, tact::SelfTrigger, tact::RequestPort<int, Topic>>
{
  using Module::Module;
};

static_assert(tact::check_application<StreamOut, ReliableIn>(), "kind");

int main() {}
