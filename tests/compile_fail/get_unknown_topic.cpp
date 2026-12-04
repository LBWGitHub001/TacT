#include "framework/preset/module/module.hpp"

struct T {};
struct U {};

struct Dummy : tact::Application<>
{};

struct M : tact::Module<Dummy, tact::SelfTrigger, tact::InPort<int, T>>
{
  using Module::Module;
  void foo() { (void)get<U>(); }
};

int main()
{
  Dummy app;
  M m(app);
  m.foo();
}
