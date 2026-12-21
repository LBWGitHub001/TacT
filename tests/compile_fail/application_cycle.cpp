#include "tact/component/application.hpp"
#include "tact/component/module.hpp"
#include "tact/trigger/input_trigger.hpp"

struct Dummy : tact::Application<>
{};

struct A : tact::Module<
               Dummy,
               tact::Listen<"B">,
               tact::InPort<int, "B">,
               tact::OutPort<int, "A">>
{};

struct B : tact::Module<
               Dummy,
               tact::Listen<"A">,
               tact::InPort<int, "A">,
               tact::OutPort<int, "B">>
{};

struct BrokenApplication : tact::Application<A, B>
{};

int main() {}
