#include "tact/component/module.hpp"

struct T {};
struct U {};

struct Dummy : tact::Application<>
{};

struct M : tact::Module<Dummy, tact::SelfTrigger, tact::TypedOutPort<int, T>>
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
