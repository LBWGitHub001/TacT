#include "framework/preset/module/module.hpp"

struct T {};
struct U {};

struct Dummy : tact::Application<>
{};

struct M : tact::Module<Dummy, tact::SelfTrigger, tact::OutPort<int, T>>
{
  using Module::Module;
  void foo() { send<U>(1); }
};

int main()
{
  Dummy app;
  M m(app);
  m.foo();
}
